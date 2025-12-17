/*
 * <кодировка символов>
 *   Cyrillic (UTF-8 with signature) - Codepage 65001
 * </кодировка символов>
 *
 * <сводка>
 *   IEcoMemoryAllocator1
 * </сводка>
 *
 * <описание>
 *   Данный исходный код описывает реализацию интерфейсов IEcoMemoryAllocator1
 * </описание>
 *
 * <автор>
 *   Copyright (c) 2016 Vladimir Bashev. All rights reserved.
 * </автор>
 *
 */

#include "IEcoSystem1.h"
#include "CEcoMemoryManager1Lab.h"

extern void* firstfit_alloc_block(CEcoMemoryManager1Lab_623E1838* pCMe, uint32_t size);
extern void firstfit_free_block(CEcoMemoryManager1Lab_623E1838* pCMe, voidptr_t pv);
extern uint32_t firstfit_get_block_size(CEcoMemoryManager1Lab_623E1838* pCMe, voidptr_t pv);

/*
 *
 * <сводка>
 *   Функция QueryInterface
 * </сводка>
 *
 * <описание>
 *   Функция QueryInterface для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_QueryInterface(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ const UGUID* riid, /* out */ voidptr_t* ppv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция AddRef для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_AddRef(/* in */ IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция Release для интерфейса IEcoMemoryAllocator1
 * </описание>
 *
 */
uint32_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Release(/* in */ IEcoMemoryAllocator1Ptr_t me) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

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
 *   Функция Alloc
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Alloc(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ uint32_t size) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));

    //return pCMe->m_pIMem->pVTbl->Alloc(pCMe->m_pIMem, size);

    /* Используем функцию выделения памяти First Fit */
    return firstfit_alloc_block(pCMe, size);
}

/*
 *
 * <сводка>
 *   Функция Free
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Free(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv) {
    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));
    //pCMe->m_pIMem->pVTbl->Free(pCMe->m_pIMem, pv);

    /* Используем функцию освобождения памяти First Fit */
    firstfit_free_block(pCMe, pv);
}

/*
 *
 * <сводка>
 *   Функция Realloc
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Realloc(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv, /* in */ uint32_t size) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));*/

    CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));
    void* new_memory;
    uint32_t old_size;
    uint32_t copy_size;
    uint8_t* src_byte;
    uint8_t* dst_byte;
    uint32_t i;

    /* Если указатель NULL, просто выделяем новую память */
    if (pv == 0) {
        return firstfit_alloc_block(pCMe, size);
    }

    /* Если размер 0, освобождаем память и возвращаем NULL */
    if (size == 0) {
        firstfit_free_block(pCMe, pv);
        return 0;
    }

    /* Получаем размер предыдущего блока */
    old_size = firstfit_get_block_size(pCMe, pv);
    
    /* Если не нашли блок (указатель невалидный) */
    if (old_size == 0) {
        /* Некорректный указатель - обрабатываем как новый выдел */
        return firstfit_alloc_block(pCMe, size);
    }
    
    /* Если новый размер меньше или равен текущему, возвращаем тот же адрес */
    if (size <= old_size) {
        return pv;
    }

    /* Выделяем новую область памяти */
    new_memory = firstfit_alloc_block(pCMe, size);
    
    if (new_memory == 0) {
        return 0;  /* Не смогли выделить новую память */
    }

    /* Определяем сколько байт копировать */
    copy_size = (old_size < size) ? old_size : size;
    src_byte = (uint8_t*)pv;
    dst_byte = (uint8_t*)new_memory;
    
    /* Побайтовое кпирование */
    for (i = 0; i < copy_size; i++) {
        dst_byte[i] = src_byte[i];
    }

    /* Освобождаем старую область */
    firstfit_free_block(pCMe, pv);

    return new_memory;
}

/*
 *
 * <сводка>
 *   Функция Copy
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Copy(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pvDst, /* in */ voidptr_t pvSrc, /* in */ uint32_t size) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));*/

    uint32_t i;
    uint8_t* dst = (uint8_t*)pvDst;
    uint8_t* src = (uint8_t*)pvSrc;

    /* Проверка параметров */
    if (pvDst == 0 || pvSrc == 0 || size == 0) {
        return pvDst;
    }

    /* Побайтовое копирование */
    for (i = 0; i < size; i++) {
        dst[i] = src[i];
    }

    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Fill
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
void* ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Fill(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pvDst, /* in */ char_t Fill, /* in */ uint32_t size) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));*/

    uint32_t i;
    uint8_t* mem = (uint8_t*)pvDst;
    uint8_t fill_byte = (uint8_t)Fill;

    /* Проверка корректности входных данных */
    if (pvDst == 0 || size == 0) {
        return pvDst;
    }

    /* Заполнение памяти заданным байтом */
    for (i = 0; i < size; i++) {
        mem[i] = fill_byte;
    }

    return pvDst;
}

/*
 *
 * <сводка>
 *   Функция Compare
 * </сводка>
 *
 * <описание>
 *   Функция
 * </описание>
 *
 */
int16_t ECOCALLMETHOD CEcoMemoryAllocator1Lab_623E1838_Compare(/* in */ IEcoMemoryAllocator1Ptr_t me, /* in */ voidptr_t pv1, /* in */ voidptr_t pv2, /* in */ uint32_t size) {
    /*CEcoMemoryManager1Lab_623E1838* pCMe = (CEcoMemoryManager1Lab_623E1838*)((uint64_t)me - sizeof(voidptr_t));*/

    uint32_t i;
    uint8_t* mem1 = (uint8_t*)pv1;
    uint8_t* mem2 = (uint8_t*)pv2;
    uint8_t byte1, byte2;

    /* Проверка параметров */
    if (pv1 == 0 || pv2 == 0 || size == 0) {
        return 0;
    }

    /* Побайтовое сравнение */
    for (i = 0; i < size; i++) {
        byte1 = mem1[i];
        byte2 = mem2[i];
        
        if (byte1 != byte2) {
            return (byte1 < byte2) ? -1 : 1;
        }
    }

    /* Области памяти идентичны */
    return 0;
}
