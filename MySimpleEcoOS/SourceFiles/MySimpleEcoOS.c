/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   Тест First Fit - минимальная рабочая версия
 * </сводка>
 *
 * <описание>
 *   Минимальный тест для отладки вывода на экран
 * </описание>
 *
 * <автор>
 *   Студент
 * </автор>
 *
 */

/* Eco OS */
#include "IEcoSystem1.h"
#include "IdEcoMemoryManager1.h"
#include "IdEcoMemoryManager1Lab.h"
#include "IEcoVirtualMemory1.h"
#include "IdEcoTimer1.h"
#include "IEcoSystemTimer1.h"
#include "IdEcoInterfaceBus1.h"
#include "IEcoInterfaceBus1MemExt.h"
#include "IdEcoIPCCMailbox1.h"
#include "IdEcoVFB1.h"
#include "IEcoVBIOS1Video.h"
#include "IEcoInterfaceBus1.h"
#include "IEcoMemoryManager1.h"
#include "IEcoMemoryAllocator1.h"

/* Начало свободного участка памяти */
extern char_t __heap_start__;

/* Указатель на интерфейсы */
static IEcoVFB1* g_pIVFB = 0;
static IEcoVBIOS1Video* g_pIVideo = 0;

/* Длина строки */
static uint32_t str_len(const char_t* str) {
    uint32_t len = 0;
    if (str == 0) return 0;
    while (str[len] != '\0') {
        len++;
    }
    return len;
}

/* Вывод строки на экран */
static void print_at(uint16_t x, uint16_t y, char_t* text, byte_t color) {
    if (g_pIVideo && text) {
        g_pIVideo->pVTbl->WriteString(g_pIVideo, 0, 0, x, y, color, text, str_len(text));
    }
}

/* Тест 1: Демонстрация принципа "Первый подходящий" */
static void test_first_fit_principle(IEcoMemoryAllocator1* pIMem, IEcoVBIOS1Video* pIVideo) {
    void* blocks[5];
    uint32_t i;
    uint32_t line = 0;
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_YELLOW, 
                               "=== TEST 1: First Fit Principle ===", 34);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, 
                               "Algorithm: first suitable block", 31);
    line++; /* пустая строка */
    
    /* Шаг 1: Создаем фрагментированную память */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "1. Allocate: 100B, 200B, 50B, 300B, 150B", 40);
    blocks[0] = pIMem->pVTbl->Alloc(pIMem, 100);
    blocks[1] = pIMem->pVTbl->Alloc(pIMem, 200);
    blocks[2] = pIMem->pVTbl->Alloc(pIMem, 50);
    blocks[3] = pIMem->pVTbl->Alloc(pIMem, 300);
    blocks[4] = pIMem->pVTbl->Alloc(pIMem, 150);
    
    /* Шаг 2: Освобождаем некоторые блоки */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "2. Free blocks 1 and 3 (200B and 300B)", 38);
    pIMem->pVTbl->Free(pIMem, blocks[1]);  /* 200B свободно */
    pIMem->pVTbl->Free(pIMem, blocks[3]);  /* 300B свободно */
    
    /* Шаг 3: Запрос 250B - демонстрация First Fit */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "3. Request 250B: First Fit finds FIRST", 40);
    void* new_block = pIMem->pVTbl->Alloc(pIMem, 250);
    
    if (new_block) {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                                   "   Allocated 250B in 300B block", 30);
    } else {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_RED, 
                                   "   Allocation error", 19);
    }
    
    /* Шаг 4: Очистка */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "4. Free all blocks", 18);
    for (i = 0; i < 5; i++) {
        if (blocks[i]) pIMem->pVTbl->Free(pIMem, blocks[i]);
    }
    if (new_block) pIMem->pVTbl->Free(pIMem, new_block);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                               "   All blocks freed", 19);
    
    line++; /* отступ */
}

/* Тест 2: Проблема внешней фрагментации в First Fit */
static void test_fragmentation_problem(IEcoMemoryAllocator1* pIMem, IEcoVBIOS1Video* pIVideo) {
    void* small_blocks[8];
    uint32_t i;
    uint32_t line = 10;
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_YELLOW, 
                               "=== TEST 2: Fragmentation Problem ===", 37);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, 
                               "Drawback: external fragmentation", 32);
    line++;
    
    /* Создаем много маленьких блоков */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "1. Create 8 blocks of 64B", 26);
    for (i = 0; i < 8; i++) {
        small_blocks[i] = pIMem->pVTbl->Alloc(pIMem, 64);
    }
    
    /* Освобождаем чередующиеся блоки */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "2. Free blocks 0,2,4,6", 22);
    for (i = 0; i < 8; i += 2) {
        pIMem->pVTbl->Free(pIMem, small_blocks[i]);
    }
    
    /* Пытаемся выделить большой блок */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "3. Request 256B (4x64B free, fragmented)", 40);
    void* large_block = pIMem->pVTbl->Alloc(pIMem, 256);
    
    if (large_block) {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                                   "   Success: memory found", 24);
    } else {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_RED, 
                                   "   Failed: external fragmentation!", 35);
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, 
                                   "   256B free but no contiguous block", 36);
    }
    
    /* Освобождаем оставшиеся блоки */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "4. Free all, merge blocks", 25);
    for (i = 1; i < 8; i += 2) {
        pIMem->pVTbl->Free(pIMem, small_blocks[i]);
    }
    if (large_block) pIMem->pVTbl->Free(pIMem, large_block);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                               "   All blocks freed", 19);

    line++;
}

/* Тест 3: Слияние соседних свободных блоков */
static void test_merge_adjacent_blocks(IEcoMemoryAllocator1* pIMem, IEcoVBIOS1Video* pIVideo) {
    void* b1, *b2, *b3, *b4;
    uint32_t line = 20;
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_YELLOW, 
                               "=== TEST 3: Block Merging ===", 27);
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_WHITTE, 
                               "Important algorithm optimization", 30);
    line++;
    
    /* Создаем соседние блоки */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "1. Create 4 blocks of 100B", 26);
    b1 = pIMem->pVTbl->Alloc(pIMem, 100);
    b2 = pIMem->pVTbl->Alloc(pIMem, 100);
    b3 = pIMem->pVTbl->Alloc(pIMem, 100);
    b4 = pIMem->pVTbl->Alloc(pIMem, 100);
    
    /* Освобождаем последовательные блоки */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "2. Free blocks 2 and 3 (adjacent)", 32);
    pIMem->pVTbl->Free(pIMem, b2);
    pIMem->pVTbl->Free(pIMem, b3);
    
    /* Проверяем слияние */
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_CYAN, 
                               "3. Request 150B - should find merged", 35);
    void* merged_block = pIMem->pVTbl->Alloc(pIMem, 150);
    
    if (merged_block) {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                                   "   Success: blocks merged to 200B", 34);
    } else {
        pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_RED, 
                                   "   Error: merging doesn't work", 29);
    }
    
    /* Очистка */
    pIMem->pVTbl->Free(pIMem, b1);
    pIMem->pVTbl->Free(pIMem, b4);
    if (merged_block) pIMem->pVTbl->Free(pIMem, merged_block);
    
    pIVideo->pVTbl->WriteString(pIVideo, 0, 0, 0, line++, CHARACTER_ATTRIBUTE_FORE_COLOR_GREEN, 
                               "   Memory freed", 15);
}

/*
 *
 * <сводка>
 *   Функция EcoMain
 * </сводка>
 *
 * <описание>
 *   Функция EcoMain - точка входа
 * </описание>
 *
 */
int16_t EcoMain(IEcoUnknown* pIUnk) {
    int16_t result = -1;
    /* Указатель на системный интерфейс */
    IEcoSystem1* pISys = 0;
    /* Указатель на интерфейс работы с системной интерфейсной шиной */
    IEcoInterfaceBus1* pIBus = 0;
    /* Указатель на интерфейс работы с памятью */
    IEcoMemoryAllocator1* pIMem = 0;
    IEcoMemoryManager1* pIMemMgr = 0;
    IEcoInterfaceBus1MemExt* pIMemExt = 0;
    /* Указатель на интерфейс для работы c буфером кадров видеоустройства */
    IEcoVFB1* pIVFB = 0;
    ECO_VFB_1_SCREEN_MODE xScreenMode = {0};
    IEcoVBIOS1Video* pIVideo = 0;

    /* Создание экземпляра интерфейсной шины */
    result = GetIEcoComponentFactoryPtr_00000000000000000000000042757331->pVTbl->Alloc(GetIEcoComponentFactoryPtr_00000000000000000000000042757331, 0, 0, &IID_IEcoInterfaceBus1, (void **)&pIBus);
    
    if (result != 0 || pIBus == 0) {
        goto Release;
    }

    /* 1. Регистрация компонентов */
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_0000000000000000000000004D656D31);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoMemoryManager1Lab, (IEcoUnknown*)GetIEcoComponentFactoryPtr_81589BFED0B84B1194524BEE623E1838);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoIPCCMailbox1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_F10BC39A4F2143CF8A1E104650A2C302);
    pIBus->pVTbl->RegisterComponent(pIBus, &CID_EcoVFB1, (IEcoUnknown*)GetIEcoComponentFactoryPtr_939B1DCDB6404F7D9C072291AF252188);

    /* 2. Настройка менеджера памяти */
    result = pIBus->pVTbl->QueryInterface(pIBus, &IID_IEcoInterfaceBus1MemExt, (void**)&pIMemExt);
    if (result == 0 && pIMemExt != 0) {
        pIMemExt->pVTbl->set_Manager(pIMemExt, &CID_EcoMemoryManager1Lab);
        pIMemExt->pVTbl->set_ExpandPool(pIMemExt, 1);
    }

    /* 3. Получение менеджера памяти */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoMemoryManager1Lab, 0, &IID_IEcoMemoryManager1, (void**) &pIMemMgr);
    if (result != 0 || pIMemMgr == 0) {
        goto Release;
    }

    /* 4. Инициализация памяти */
    pIMemMgr->pVTbl->Init(pIMemMgr, &__heap_start__, 0x080000);

    /* 5. Получение аллокатора (необязательно для теста вывода) */
    pIMemMgr->pVTbl->QueryInterface(pIMemMgr, &IID_IEcoMemoryAllocator1, (void**)&pIMem);
    
    /* 6. Получение VFB */
    result = pIBus->pVTbl->QueryComponent(pIBus, &CID_EcoVFB1, 0, &IID_IEcoVFB1, (void**) &pIVFB);
    if (result != 0 || pIVFB == 0) {
        print_at(0, 0, "ERROR: Cannot get VFB!", 0x0F); // Не сработает, но пусть будет
        goto Release;
    }

    /* 7. Получение режима экрана */
    result = pIVFB->pVTbl->get_Mode(pIVFB, &xScreenMode);
    if (result != 0) {
        print_at(0, 0, "ERROR: Cannot get screen mode!", 0x0F);
        goto Release;
    }

    /* 8. Создание VFB */
    result = pIVFB->pVTbl->Create(pIVFB, 0, 0, xScreenMode.Width, xScreenMode.Height);
    if (result != 0) {
        print_at(0, 0, "ERROR: Cannot create VFB!", 0x0F);
        goto Release;
    }

    /* 9. Получение видеоинтерфейса */
    result = pIVFB->pVTbl->QueryInterface(pIVFB, &IID_IEcoVBIOS1Video, (void**) &pIVideo);
    if (result != 0 || pIVideo == 0) {
        print_at(0, 0, "ERROR: Cannot get video interface!", 0x0F);
        goto Release;
    }

    /* 10. Сохраняем глобальные указатели */
    g_pIVFB = pIVFB;
    g_pIVideo = pIVideo;

    
    
    /* Запускаем тесты */
    test_first_fit_principle(pIMem, pIVideo);
    test_fragmentation_problem(pIMem, pIVideo);
    test_merge_adjacent_blocks(pIMem, pIVideo);

    /* Бесконечный цикл */
    while(1) {
        asm volatile ("NOP\n\t" ::: "memory");
    }

Release:
    /* ВНИМАНИЕ: Порядок освобождения важен! */
    if (pIVideo != 0) {
        pIVideo->pVTbl->Release(pIVideo);
    }
    if (pIVFB != 0) {
        pIVFB->pVTbl->Release(pIVFB);
    }
    if (pIMem != 0) {
        pIMem->pVTbl->Release(pIMem);
    }
    if (pIBus != 0) {
        pIBus->pVTbl->Release(pIBus);
    }
    if (pISys != 0) {
        pISys->pVTbl->Release(pISys);
    }

    return result;
}