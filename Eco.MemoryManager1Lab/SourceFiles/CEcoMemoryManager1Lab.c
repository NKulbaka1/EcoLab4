/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   CEcoMemoryManager1Lab_623E1838
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов CEcoMemoryManager1Lab_623E1838
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2018 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "IEcoInterfaceBus1.h"
#include "IdEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "CEcoMemoryManager1Lab.h"
#include "CEcoMemoryAllocator1Lab.h"
#include "CEcoVirtualMemory1Lab.h"

/* Выделяем память под один экземпляр */
CEcoMemoryManager1Lab_623E1838 g_xCEcoMemoryManager1Lab_623E1838 = {0};

/* Структура для управления блоками памяти */
typedef struct MemorySegment {
    uint32_t segment_size;       /* Размер сегмента в байтах */
    uint32_t start_offset;       /* Смещение от начала кучи */
    uint8_t is_allocated;        /* 0 = свободен, 1 = занят */
    uint8_t padding[3];          /* Выравнивание */
} MemorySegment;

/* Двунаправленный список сегментов для лучшего управления */
typedef struct SegmentNode {
    MemorySegment segment;
    struct SegmentNode* next;
    struct SegmentNode* prev;
} SegmentNode;

#define MEMORY_ALIGNMENT 16
#define MAX_SEGMENTS 512
#define SEGMENT_OVERHEAD sizeof(SegmentNode)

#define ALIGN_SIZE(sz) (((sz) + MEMORY_ALIGNMENT - 1) & ~(MEMORY_ALIGNMENT - 1))

/* Глобальные переменные для управления памятью */
static SegmentNode* g_segment_list = 0;
static SegmentNode g_segment_pool[MAX_SEGMENTS];
static uint32_t g_used_segments = 0;
static void* g_heap_base = 0;
static uint32_t g_heap_size = 0;

/* Инициализация системы сегментов */
static int init_segment_system(void* heap_start, uint32_t heap_size) {
    if (heap_start == 0 || heap_size < SEGMENT_OVERHEAD * 2) {
        return -1;
    }
    
    g_heap_base = heap_start;
    g_heap_size = heap_size;
    g_used_segments = 0;
    
    /* Создаем первый сегмент - всю свободную память */
    g_segment_list = &g_segment_pool[0];
    g_segment_list->segment.segment_size = heap_size - SEGMENT_OVERHEAD;
    g_segment_list->segment.start_offset = 0;
    g_segment_list->segment.is_allocated = 0;
    g_segment_list->next = 0;
    g_segment_list->prev = 0;
    
    g_used_segments = 1;
    return 0;
}

/* Поиск свободного сегмента по алгоритму First Fit */
static SegmentNode* find_first_fit_segment(uint32_t required_size) {
    SegmentNode* current = g_segment_list;
    uint32_t aligned_size = ALIGN_SIZE(required_size);
    
    while (current != 0) {
        if (current->segment.is_allocated == 0 && 
            current->segment.segment_size >= aligned_size) {
            return current;  /* First Fit: нашли первый подходящий - возвращаем */
        }
        current = current->next;
    }
    
    return 0;  /* Не нашли подходящий сегмент */
}

/* Разделение сегмента если остаток достаточно большой */
static int split_segment_if_needed(SegmentNode* segment, uint32_t allocated_size) {
    uint32_t remaining_size = segment->segment.segment_size - allocated_size;
    
    /* Если остаток достаточно большой для нового сегмента */
    if (remaining_size >= SEGMENT_OVERHEAD + MEMORY_ALIGNMENT && 
        g_used_segments < MAX_SEGMENTS - 1) {
        
        /* Создаем новый сегмент для остатка */
        SegmentNode* new_segment = &g_segment_pool[g_used_segments];
        new_segment->segment.segment_size = remaining_size - SEGMENT_OVERHEAD;
        new_segment->segment.start_offset = segment->segment.start_offset + 
                                           SEGMENT_OVERHEAD + allocated_size;
        new_segment->segment.is_allocated = 0;
        
        /* Вставляем новый сегмент после текущего */
        new_segment->next = segment->next;
        new_segment->prev = segment;
        
        if (segment->next != 0) {
            segment->next->prev = new_segment;
        }
        segment->next = new_segment;
        
        /* Уменьшаем размер текущего сегмента */
        segment->segment.segment_size = allocated_size;
        
        g_used_segments++;
        return 1;  /* Сегмент был разделен */
    }
    
    return 0;  /* Сегмент не был разделен */
}

/* Слияние соседних свободных сегментов */
static void merge_free_segments() {
    SegmentNode* current = g_segment_list;
    
    while (current != 0 && current->next != 0) {
        if (current->segment.is_allocated == 0 && 
            current->next->segment.is_allocated == 0) {
            
            /* Объединяем текущий сегмент со следующим */
            SegmentNode* next_segment = current->next;
            
            /* Увеличиваем размер текущего сегмента */
            current->segment.segment_size += SEGMENT_OVERHEAD + 
                                            next_segment->segment.segment_size;
            
            /* Удаляем следующий сегмент из списка */
            current->next = next_segment->next;
            if (next_segment->next != 0) {
                next_segment->next->prev = current;
            }
            
            /* Помечаем удаленный сегмент как неиспользуемый */
            next_segment->segment.segment_size = 0;
            next_segment->segment.is_allocated = 0xFF;
            
            /* Не уменьшаем g_used_segments для простоты */
            continue;  /* Проверяем снова тот же сегмент */
        }
        current = current->next;
    }
}

/* Алгоритм First Fit: выделение блока памяти */
void* firstfit_alloc_block(CEcoMemoryManager1Lab_623E1838* pCMe, uint32_t size) {
    SegmentNode* segment;
    uint32_t aligned_size;
    
    if (size == 0 || g_segment_list == 0) {
        return 0;
    }
    
    aligned_size = ALIGN_SIZE(size);
    
    /* First Fit: ищем первый подходящий сегмент */
    segment = find_first_fit_segment(aligned_size);
    
    if (segment == 0) {
        return 0;  /* Не нашли подходящий сегмент */
    }
    
    /* Разделяем сегмент если нужно */
    split_segment_if_needed(segment, aligned_size);
    
    /* Помечаем сегмент как занятый */
    segment->segment.is_allocated = 1;
    
    /* Обновляем статистику в основном классе */
    pCMe->m_iAllocSize += segment->segment.segment_size;
    pCMe->m_iBlockNum++;
    
    /* Возвращаем указатель на данные (после заголовка сегмента) */
    return (void*)((char_t*)g_heap_base + segment->segment.start_offset + SEGMENT_OVERHEAD);
}

/* Освобождение блока памяти */
void firstfit_free_block(CEcoMemoryManager1Lab_623E1838* pCMe, void* ptr) {
    SegmentNode* segment;
    
    if (ptr == 0 || g_heap_base == 0) {
        return;
    }
    
    /* Находим соответствующий сегмент, сравнивая указатели напрямую */
    segment = g_segment_list;
    while (segment != 0) {
        /* Вычисляем указатель на данные этого сегмента */
        uint8_t* segment_data = (uint8_t*)g_heap_base + 
                                segment->segment.start_offset + 
                                SEGMENT_OVERHEAD;
        
        /* Сравниваем с переданным указателем */
        if (segment_data == (uint8_t*)ptr && 
            segment->segment.is_allocated == 1) {
            break;
        }
        segment = segment->next;
    }
    
    if (segment == 0) {
        return;  /* Не нашли сегмент */
    }
    
    /* Обновляем статистику */
    pCMe->m_iAllocSize -= segment->segment.segment_size;
    pCMe->m_iBlockNum--;
    
    /* Помечаем сегмент как свободный */
    segment->segment.is_allocated = 0;
    
    /* Сливаем соседние свободные сегменты */
    merge_free_segments();
}

/* Получение размера блока */
uint32_t firstfit_get_block_size(CEcoMemoryManager1Lab_623E1838* pCMe, void* ptr) {
    SegmentNode* segment;
    uint32_t offset;
    
    if (ptr == 0 || g_heap_base == 0) {
        return 0;
    }
    
    offset = (uint32_t)((char_t*)ptr - (char_t*)g_heap_base - SEGMENT_OVERHEAD);
    
    segment = g_segment_list;
    while (segment != 0) {
        if (segment->segment.start_offset == offset && 
            segment->segment.is_allocated == 1) {
            return segment->segment.segment_size;
        }
        segment = segment->next;
    }
    
    return 0;
}

/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_QueryInterface(/* in */ IEcoMemoryManager1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателей */
    if (me == 0 || ppv == 0) {
        return ERR_ECO_POINTER;
    }

    /* Проверка и получение запрошенного интерфейса */
    if ( IsEqualUGUID(riid, &IID_IEcoMemoryManager1) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoMemoryAllocator1) ) {
        *ppv = &pCMe->m_pVTblIMem;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoVirtualMemory1) ) {
        *ppv = &pCMe->m_pVTblIVirtual;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else if ( IsEqualUGUID(riid, &IID_IEcoUnknown) ) {
        *ppv = &pCMe->m_pVTblIMgr;
        pCMe->m_pVTblIMgr->AddRef((IEcoMemoryManager1*)pCMe);
    }
    else {
        *ppv = 0;
        return ERR_ECO_NOINTERFACE;
    }
    return ERR_ECO_SUCCESES;
}

/*
 *
 * <сводка>
 *   Функция AddRef
 * </сводка>
 *
 * <описание>
 *   Функция AddRef для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_AddRef(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателя */
    if (me == 0 ) {
        return -1;
    }

    return atomicincrement_int32_t(&pCMe->m_cRef);
}

/*
 *
 * <сводка>
 *   Функция Release
 * </сводка>
 *
 * <описание>
 *   Функция Release для интерфейса IEcoMemoryManager1Lab
 * </описание>
 *
 */
static uint32_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Release(/* in */ IEcoMemoryManager1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателя */
    if (me == 0 ) {
        return -1;
    }

    /* Уменьшение счетчика ссылок на компонент */
    atomicdecrement_int32_t(&pCMe->m_cRef);

    /* В случае обнуления счетчика, освобождение данных экземпляра */
    if ( pCMe->m_cRef == 0 ) {
        deleteCEcoMemoryManager1Lab_623E1838((IEcoMemoryManager1*)pCMe);
        return 0;
    }
    return pCMe->m_cRef;
}

/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
static int16_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_Init(/* in */ IEcoMemoryManager1Ptr_t me, /* in */ voidptr_t startAddress, /* in */ uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    if (me == 0 || startAddress == 0 || size < SEGMENT_OVERHEAD * 2) {
        return -1;
    }

    /* Сохраняем параметры в основном классе */
    pCMe->m_pHeapStart = (char_t*)startAddress;
    pCMe->m_pHeapEnd = (char_t*)startAddress + size;
    pCMe->m_iHeapSize = size;
    pCMe->m_iAllocSize = 0;
    pCMe->m_iBlockNum = 0;
    pCMe->m_pHeapBreak = pCMe->m_pHeapStart;

    /* Инициализируем нашу систему сегментов */
    if (init_segment_system(startAddress, size) != 0) {
        return -1;
    }

    /* Инициализируем базовый менеджер памяти если он есть */
    if (pCMe->m_pIMemMgr != 0) {
        pCMe->m_pIMemMgr->pVTbl->Init(pCMe->m_pIMemMgr, startAddress, size);
        pCMe->m_pIMemMgr->pVTbl->QueryInterface(pCMe->m_pIMemMgr, &IID_IEcoMemoryAllocator1, (voidptr_t)&pCMe->m_pIMem);
    }

    return 0;
}

/*
 *
 * <сводка>
 *   Функция get_Status
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_Status(/* in */ IEcoMemoryManager1Ptr_t me, /* in | out */ ECOMEMORYMANAGER1STATUS* status) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;

    /* Проверка указателей */
    if (me == 0 || status == 0) {
        return 0;
    }

    status->lowAddr = (uint32_t)((uint64_t)pCMe->m_pHeapStart);
    status->highAddr = (uint32_t)((uint64_t)pCMe->m_pHeapStart >> 32);
    status->totalSize = pCMe->m_iHeapSize;
    status->freeSize = status->totalSize - pCMe->m_iAllocSize;
    status->usedBlocks = pCMe->m_iBlockNum;

    return 1;
}

/*
 *
 * <сводка>
 *   Функция get_UsedBlocks
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
static bool_t ECOCALLMETHOD CEcoMemoryManager1Lab_623E1838_get_UsedBlocks(/* in */ IEcoMemoryManager1Ptr_t me, /* in | out */ ECOMEMORYMANAGER1BLOCK* blocks, /* in | out */ uint32_t* sizeInBlocks) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;*/

    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    SegmentNode* current;
    uint32_t block_count = 0;
    uint32_t max_blocks;

    if (me == 0 || blocks == 0 || sizeInBlocks == 0) {
        return 0;
    }

    max_blocks = *sizeInBlocks;
    current = g_segment_list;

    while (current != 0 && block_count < max_blocks) {
        if (current->segment.is_allocated == 1) {
            uint64_t addr = (uint64_t)(pCMe->m_pHeapStart + current->segment.start_offset + SEGMENT_OVERHEAD);
            blocks[block_count].lowAddr = (uint32_t)addr;
            blocks[block_count].highAddr = (uint32_t)(addr >> 32);
            blocks[block_count].size = current->segment.segment_size;
            block_count++;
        }
        current = current->next;
    }

    *sizeInBlocks = block_count;
    return 1;
}

/*
 *
 * <сводка>
 *   Функция Init
 * </сводка>
 *
 * <описание>
 *   Функция инициализации экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD initCEcoMemoryManager1Lab_623E1838(/*in*/ IEcoMemoryManager1Ptr_t me, /* in */ IEcoUnknownPtr_t pIUnkSystem) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;*/

    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)me;
    IEcoInterfaceBus1* pIBus = 0;
    int16_t result = -1;

    /* Проверка указателей */
    if (me == 0 ) {
        return -1;
    }

    /* Сохранение указателя на системный интерфейс */
    pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;
    
    /* Инициализация данных */
    pCMe->m_iBlockNum = 0;
    pCMe->m_iHeapSize = 0;
    pCMe->m_iAllocSize = 0;
    pCMe->m_pHeapStart = 0;
    pCMe->m_pHeapBreak = 0;
    pCMe->m_pHeapEnd = 0;
    pCMe->m_mutex = 0;

    /* Получение интерфейса шины */
    if (pCMe->m_pISys != 0) {
        result = pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (voidptr_t)&pIBus);
        if (result == 0 && pIBus != 0) {
            /* Получение базового менеджера памяти */
            result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pCMe->m_pIMemMgr);
            pIBus->pVTbl->Release(pIBus);
        }
    }

    return 0;
}

/* Create Virtual Table */
IEcoMemoryManager1VTbl g_x00000000000000000000B00000000101VTbl_623E1838 = {
    CEcoMemoryManager1Lab_623E1838_QueryInterface,
    CEcoMemoryManager1Lab_623E1838_AddRef,
    CEcoMemoryManager1Lab_623E1838_Release,
    CEcoMemoryManager1Lab_623E1838_Init,
    CEcoMemoryManager1Lab_623E1838_get_Status,
    CEcoMemoryManager1Lab_623E1838_get_UsedBlocks
};

/* Create Virtual Table */
IEcoMemoryAllocator1VTbl g_x00000000000000000000B00000000102VTbl_623E1838 = {
    CEcoMemoryAllocator1Lab_623E1838_QueryInterface,
    CEcoMemoryAllocator1Lab_623E1838_AddRef,
    CEcoMemoryAllocator1Lab_623E1838_Release,
    CEcoMemoryAllocator1Lab_623E1838_Alloc,
    CEcoMemoryAllocator1Lab_623E1838_Free,
    CEcoMemoryAllocator1Lab_623E1838_Realloc,
    CEcoMemoryAllocator1Lab_623E1838_Copy,
    CEcoMemoryAllocator1Lab_623E1838_Fill,
    CEcoMemoryAllocator1Lab_623E1838_Compare
};

/* Create Virtual Table */
IEcoVirtualMemory1VTbl g_x00000000000000000000B00000000103VTbl_623E1838 = {
    CEcoVirtualMemory1Lab_623E1838_QueryInterface,
    CEcoVirtualMemory1Lab_623E1838_AddRef,
    CEcoVirtualMemory1Lab_623E1838_Release,
    CEcoVirtualMemory1Lab_623E1838_Init,
    CEcoVirtualMemory1Lab_623E1838_Alloc,
    CEcoVirtualMemory1Lab_623E1838_Free
};

/*
 *
 * <сводка>
 *   Функция Create
 * </сводка>
 *
 * <описание>
 *   Функция создания экземпляра
 * </описание>
 *
 */
int16_t ECOCALLMETHOD createCEcoMemoryManager1Lab_623E1838(/* in */ IEcoUnknownPtr_t pIUnkSystem, /* in */ IEcoUnknownPtr_t pIUnkOuter, /* out */ IEcoMemoryManager1Ptr_t* ppIMemMgr) {
    CEcoMemoryManager1Lab_623E1838* pCMe = 0;
    int16_t result = -1;
    IEcoInterfaceBus1* pIBus = 0;

    /* Проверка указателей */
    if (ppIMemMgr == 0) {
        return result;
    }

    /* Получение указателя на структуру компонента управления памятью расположенной в области инициализированных данных */
    pCMe = &g_xCEcoMemoryManager1Lab_623E1838;

    /* Проверка счетчика ссылок на компонент */
    if (pCMe->m_cRef == 0 ) {
        /* Установка счетчика ссылок на компонент */
        pCMe->m_cRef = 1;

        /* Сохранение указателя на системный интерфейс */
        pCMe->m_pISys = (IEcoSystem1*)pIUnkSystem;

        /* Создание таблицы функций интерфейса IEcoMemoryManager1 */
        pCMe->m_pVTblIMgr = &g_x00000000000000000000B00000000101VTbl_623E1838;

        /* Создание таблицы функций интерфейса IEcoMemoryAllocator1 */
        pCMe->m_pVTblIMem = &g_x00000000000000000000B00000000102VTbl_623E1838;

        /* Создание таблицы функций интерфейса IEcoMemoryAllocator1 */
        pCMe->m_pVTblIVirtual = &g_x00000000000000000000B00000000103VTbl_623E1838;

        /* Инициализация данных */
        pCMe->m_iBlockNum = 0;
        pCMe->m_iHeapSize = 0;
        pCMe->m_iAllocSize = 0;
        pCMe->m_pHeapStart = 0;
        pCMe->m_pHeapBreak = 0;
        pCMe->m_pHeapEnd = 0;
        pCMe->m_mutex = 0;

        /* Получение интерфейса управления памятью */
        pCMe->m_pIMemMgr= 0;
        pCMe->m_pISys->pVTbl->QueryInterface(pCMe->m_pISys, &IID_IEcoInterfaceBus1, (voidptr_t)&pIBus);
        result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1, 0, &IID_IEcoMemoryManager1, (void**) &pCMe->m_pIMemMgr);
        if (result != 0 || pCMe->m_pIMemMgr == 0) {
            /* Возврат в случае ошибки */
            return result;
        }
        /* Получение интерфейса для работы с прошивкой */
#ifdef ECO_BCM283X
        pCMe->m_pIProperty = 0;
        result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoIPCCMailbox1, 0, &IID_IEcoIPCCMailbox1, (voidptr_t*) &pCMe->m_pIProperty);
#endif
    }
    else {
        pCMe->m_cRef++;
    }

    /* Возврат указателя на интерфейс */
    *ppIMemMgr = (IEcoMemoryManager1*)pCMe;

    return 0;
}

/*
 *
 * <сводка>
 *   Функция Delete
 * </сводка>
 *
 * <описание>
 *   Функция освобождения экземпляра
 * </описание>
 *
 */
void ECOCALLMETHOD deleteCEcoMemoryManager1Lab_623E1838(/* in */ IEcoMemoryManager1* pIMemMgr) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)pIMemMgr;*/

    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)pIMemMgr;
    
    if (pCMe != 0) {
        if (pCMe->m_pIMemMgr != 0) {
            pCMe->m_pIMemMgr->pVTbl->Release(pCMe->m_pIMemMgr);
        }
        if (pCMe->m_pIProperty != 0) {
            pCMe->m_pIProperty->pVTbl->Release(pCMe->m_pIProperty);
        }
        if (pCMe->m_pISys != 0) {
            pCMe->m_pISys->pVTbl->Release(pCMe->m_pISys);
        }
    }
}
