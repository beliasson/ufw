/*
 * Copyright (c) 2019-2026 ufw workers, All rights reserved.
 *
 * Terms for redistribution and use can be found in LICENCE.
 */

#ifndef INC_UFW_REGISTER_TABLE_H
#define INC_UFW_REGISTER_TABLE_H

/**
 * @addtogroup registers Register Table
 *
 * Featureful register table implementation
 *
 * @{
 *
 * @file ufw/register-table.h
 * @brief Register Table API
 *
 * @}
 */

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <ufw/bit-operations.h>
#include <ufw/register-definitions.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Data types */

typedef uint16_t AreaHandle;
#define AREA_HANDLE_MAX UINT16_MAX

typedef uint32_t RegisterHandle;
#define REGISTER_HANDLE_MAX UINT32_MAX

typedef uint16_t RegisterAtom;
#define REGISTER_ATOM_MAX UINT16_MAX

typedef uint32_t RegisterAddress;
#define REGISTER_ADDRESS_MAX UINT32_MAX

typedef uint32_t RegisterOffset;
#define REGISTER_OFFSET_MAX UINT32_MAX

/* A couple of forward declarations */
typedef struct RegisterArea RegisterArea;
typedef struct RegisterEntry RegisterEntry;
typedef struct RegisterValue RegisterValue;

typedef enum RegisterAccessCode {
    REG_ACCESS_SUCCESS,
    REG_ACCESS_FAILURE,
    REG_ACCESS_UNINITIALISED,
    REG_ACCESS_NOENTRY,
    REG_ACCESS_RANGE,
    REG_ACCESS_INVALID,
    REG_ACCESS_READONLY,
    REG_ACCESS_IO_ERROR,
} RegisterAccessCode;

typedef struct RegisterAccess {
    RegisterAccessCode code;
    RegisterAddress address;
} RegisterAccess;

#define REG_ACCESS_RESULT_INIT { .code = REG_ACCESS_SUCCESS, .address = 0u }

typedef enum RegisterInitCode {
    REG_INIT_SUCCESS,
    REG_INIT_TABLE_INVALID,
    REG_INIT_NO_AREAS,
    REG_INIT_TOO_MANY_AREAS,
    REG_INIT_AREA_INVALID_ORDER,
    REG_INIT_AREA_ADDRESS_OVERLAP,
    REG_INIT_TOO_MANY_ENTRIES,
    REG_INIT_ENTRY_INVALID_ORDER,
    REG_INIT_ENTRY_ADDRESS_OVERLAP,
    REG_INIT_ENTRY_IN_MEMORY_HOLE,
    REG_INIT_ENTRY_INVALID_DEFAULT
} RegisterInitCode;

typedef struct RegisterInit {
    RegisterInitCode code;
    union {
        AreaHandle area;
        RegisterHandle entry;
        RegisterAddress address;
    } pos;
} RegisterInit;

#define REG_INIT_RESULT_INIT { .code = REG_INIT_SUCCESS, .pos.address = 0u }

typedef bool(*registerSer)(const RegisterValue, RegisterAtom*, bool);
typedef bool(*registerDes)(const RegisterAtom*, RegisterValue*, bool);
typedef bool(*validatorFunction)(const RegisterEntry*, RegisterValue);

typedef RegisterAccess(*registerRead)(
    const RegisterArea*, RegisterAtom*, RegisterOffset, RegisterOffset);
typedef RegisterAccess(*registerWrite)(
    RegisterArea*, const RegisterAtom*, RegisterOffset, RegisterOffset);

typedef enum __attribute__((__packed__)) RegisterType {
    REG_TYPE_UINT16,
    REG_TYPE_UINT32,
    REG_TYPE_UINT64,
    REG_TYPE_SINT16,
    REG_TYPE_SINT32,
    REG_TYPE_SINT64,
    REG_TYPE_FLOAT32,
    REG_TYPE_FLOAT64,
    REG_TYPE_INVALID
} RegisterType;

typedef union RegisterValueU {
    uint16_t u16;
    uint32_t u32;
    uint64_t u64;
    int16_t s16;
    int32_t s32;
    int64_t s64;
    float f32;
    double f64;
} RegisterValueU;

struct RegisterValue {
    RegisterType type;
    RegisterValueU value;
};

typedef struct RegisterSerDes {
    registerSer ser;
    registerDes des;
} RegisterSerDes;

typedef enum __attribute__((__packed__)) RegisterFlags {
    REG_FLAG_VAL_TRIVIAL      = 0,
    REG_FLAG_VAL_FAIL         = (1U << 0U),
    REG_FLAG_VAL_MIN          = (1U << 1U),
    REG_FLAG_VAL_MAX          = (1U << 2U),
    REG_FLAG_VAL_RANGE        = REG_FLAG_VAL_MIN | REG_FLAG_VAL_MAX,
    REG_FLAG_VAL_CALLBACK     = (1U << 3U),
    REG_FLAG_VAL_MASK = REG_FLAG_VAL_FAIL | REG_FLAG_VAL_MIN | REG_FLAG_VAL_MAX | REG_FLAG_VAL_CALLBACK,
    REG_FLAG_FIELD_OFFSET = (1U << 4U),
    REG_FLAG_USER_PTR     = (1U << 5U),
} RegisterFlags;


typedef enum RegisterEntryFlags {
    REG_EF_TOUCHED = (1U << 0U)
} RegisterEntryFlags;

struct RegisterEntry {
    RegisterAddress address;
    RegisterArea *area;
    RegisterOffset offset;
    const void *reg_data;
    char *name;
    RegisterType type;
    uint8_t type_flags;
    uint8_t flags;
};

#define REGISTER_ENTRY_END                                  \
    { .address = 0, .area = NULL, .offset = 0,              \
      .reg_data = NULL, .name = NULL,                       \
      .type = REG_TYPE_INVALID, .type_flags = 0,            \
      .flags = 0 }

typedef enum RegisterAreaFlags {
    REG_AF_READABLE      = (1U << 0U),
    REG_AF_WRITEABLE     = (1U << 1U),
    REG_AF_SKIP_DEFAULTS = (1U << 2U)
} RegisterAreaFlags;

#define REG_AF_RW (REG_AF_READABLE | REG_AF_WRITEABLE)

struct RegisterArea {
    registerRead read;
    registerWrite write;
    uint16_t flags;
    RegisterAddress base;
    RegisterOffset size;
    struct {
        RegisterHandle first;
        RegisterHandle last;
        RegisterOffset count;
    } entry;
    RegisterAtom *mem;
#ifdef REGISTER_TABLE_WITH_AREA_USER_DATA
    void *user;
#endif /* REGISTER_TABLE_WITH_AREA_USER_DATA */
};

#define REGISTER_AREA_END                                   \
    { .read = NULL, .write = NULL,                          \
      .flags = 0,                                           \
      .base = 0, .size = 0,                                 \
      .entry.first = 0, .entry.last = 0, .entry.count = 0,  \
      .mem = NULL }

typedef enum RegisterTableFlags {
    REG_TF_INITIALISED = (1U << 0U),
    REG_TF_DURING_INIT = (1U << 1U),
    REG_TF_BIG_ENDIAN  = (1U << 2U)
} RegisterTableFlags;

typedef struct RegisterTable {
    uint16_t flags;
    AreaHandle areas;
    RegisterArea *area;
    RegisterHandle entries;
    RegisterEntry *entry;
} RegisterTable;

typedef int(*registerCallback)(RegisterTable*, RegisterHandle, void*);

/* Public API Macros and Functions */

/* Area Macros */

#define MAKE_CUSTOM_AREA(READ,WRITE,ADDR,SIZE,FLAGS)  \
    { .read  = (READ),                                \
      .write = (WRITE),                               \
      .flags = (FLAGS),                               \
      .base  = (ADDR),                                \
      .size  = (SIZE),                                \
      .mem   = NULL }

#define CUSTOM_AREA(R,W,A,S) MAKE_CUSTOM_AREA(R,W,A,S,REG_AF_RW)
#define CUSTOM_AREA_RO(R,A,S) MAKE_CUSTOM_AREA(R,NULL,A,S,REG_AF_READABLE)
#define CUSTOM_AREA_WO(W,A,S) MAKE_CUSTOM_AREA(NULL,W,A,S,REG_AF_WRITEABLE)

#define MAKE_MEMORY_AREA(ADDR,SIZE,FLAGS)   \
    { .read  = reg_mem_read,                \
      .write = reg_mem_write,               \
      .flags = (FLAGS),                     \
      .base  = (ADDR),                      \
      .size  = (SIZE),                      \
      .mem   = (RegisterAtom[SIZE]) { 0 } }

#define MEMORY_AREA(A,S) MAKE_MEMORY_AREA(A,S,REG_AF_RW)
#define MEMORY_AREA_RO(A,S) MAKE_MEMORY_AREA(A,S,REG_AF_READABLE)
#define MEMORY_AREA_WO(A,S) MAKE_MEMORY_AREA(A,S,REG_AF_WRITEABLE)

/* Entry Macros */

#ifdef REGISTER_TABLE_WITH_NAMES
#define REGCOMMON(IDX,ADDR,TYPE) \
    .address = (ADDR),           \
    .name = #IDX
#else
#define REGCOMMON(IDX,ADDR,TYPE) \
    .address = (ADDR),           \
    .name = NULL
#endif

/* Helpers for reg_data compound literals */
#define REG_PACKED_DATA(...)                                               \
    (&(const struct __attribute__((__packed__)) { __VA_ARGS__ })
#define REG_TYPEOF_MEMBER(MEMBER) __typeof__(((RegisterValueU*)0)->MEMBER)
#define RT(M) REG_TYPEOF_MEMBER(M)

#define MAKE_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,USR)                        \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_USER_PTR,                 \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; void *user;           \
                  ){ DEFAULT, (USR) }) }

#define MAKE_FAIL_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,USR)                   \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_FAIL | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; void *user;           \
                  ){ DEFAULT, (USR) }) }

#define MAKE_MIN_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,USR)                \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MIN | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  void *user;){ DEFAULT, MIN, (USR) }) }

#define MAKE_MAX_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MAX,USR)                \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MAX | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) max;       \
                  void *user;){ DEFAULT, MAX, (USR) }) }

#define MAKE_RANGE_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,MAX,USR)          \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_RANGE | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  RT(MEMBER) max; void *user;){ DEFAULT, MIN, MAX, (USR) }) }

#define MAKE_VALIDATOR_REGISTERx(IDX,ADDR,TYPE,MEMBER,DEFAULT,FNC,USR)          \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_CALLBACK | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; validatorFunction cb;  \
                  void *user;){ DEFAULT, (FNC), (USR) }) }

#define MAKE_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT)                             \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_TRIVIAL,               \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;){ DEFAULT }) }

#define MAKE_FAIL_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT)                        \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_FAIL,                  \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;){ DEFAULT }) }

#define MAKE_MIN_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN)                     \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MIN,                   \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  ){ DEFAULT, MIN }) }

#define MAKE_MAX_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT,MAX)                     \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MAX,                   \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) max;       \
                  ){ DEFAULT, MAX }) }

#define MAKE_RANGE_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,MAX)               \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_RANGE,                 \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  RT(MEMBER) max;){ DEFAULT, MIN, MAX }) }

#define MAKE_VALIDATOR_REGISTER(IDX,ADDR,TYPE,MEMBER,DEFAULT,FNC)               \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_CALLBACK,              \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; validatorFunction cb;  \
                  ){ DEFAULT, (FNC) }) }

/* Field-offset variants: reg_data = {typed slots..., uint16_t field_offset} */

#define MAKE_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,STRUCT,FIELD,USR)     \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;                       \
                  uint16_t field_offset; void *user;){                          \
                  DEFAULT, offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_FAIL_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,STRUCT,FIELD,USR) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_FAIL | REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;                       \
                  uint16_t field_offset; void *user;){                          \
                  DEFAULT, offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_MIN_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,STRUCT,FIELD,USR) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MIN | REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  uint16_t field_offset; void *user;){                          \
                  DEFAULT, MIN, offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_MAX_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MAX,STRUCT,FIELD,USR) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MAX | REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) max;       \
                  uint16_t field_offset; void *user;){                          \
                  DEFAULT, MAX, offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_RANGE_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,MAX,STRUCT,FIELD,USR) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_RANGE | REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  RT(MEMBER) max; uint16_t field_offset; void *user;){          \
                  DEFAULT, MIN, MAX, offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_VALIDATOR_REGISTERfx(IDX,ADDR,TYPE,MEMBER,DEFAULT,FNC,STRUCT,FIELD,USR) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_CALLBACK | REG_FLAG_FIELD_OFFSET | REG_FLAG_USER_PTR, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; validatorFunction cb;  \
                  uint16_t field_offset; void *user;){                          \
                  DEFAULT, (FNC), offsetof(STRUCT, FIELD), (USR) }) }

#define MAKE_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,STRUCT,FIELD)                \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_FIELD_OFFSET,              \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;                       \
                  uint16_t field_offset;){ DEFAULT,                             \
                  offsetof(STRUCT, FIELD) }) }

#define MAKE_FAIL_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,STRUCT,FIELD)          \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_FAIL | REG_FLAG_FIELD_OFFSET, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def;                       \
                  uint16_t field_offset;){ DEFAULT,                             \
                  offsetof(STRUCT, FIELD) }) }

#define MAKE_MIN_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,STRUCT,FIELD)       \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MIN | REG_FLAG_FIELD_OFFSET, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  uint16_t field_offset;){ DEFAULT, MIN,                        \
                  offsetof(STRUCT, FIELD) }) }

#define MAKE_MAX_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,MAX,STRUCT,FIELD)       \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_MAX | REG_FLAG_FIELD_OFFSET, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) max;       \
                  uint16_t field_offset;){ DEFAULT, MAX,                        \
                  offsetof(STRUCT, FIELD) }) }

#define MAKE_RANGE_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,MIN,MAX,STRUCT,FIELD) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_RANGE | REG_FLAG_FIELD_OFFSET, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; RT(MEMBER) min;       \
                  RT(MEMBER) max; uint16_t field_offset;){ DEFAULT, MIN, MAX,   \
                  offsetof(STRUCT, FIELD) }) }

#define MAKE_VALIDATOR_REGISTERf(IDX,ADDR,TYPE,MEMBER,DEFAULT,FNC,STRUCT,FIELD) \
    [IDX] = { REGCOMMON(IDX,ADDR,TYPE),                                         \
              .type = (TYPE), .type_flags = REG_FLAG_VAL_CALLBACK | REG_FLAG_FIELD_OFFSET, \
              .reg_data = REG_PACKED_DATA(RT(MEMBER) def; validatorFunction cb;  \
                  uint16_t field_offset;){ DEFAULT, (FNC),                      \
                  offsetof(STRUCT, FIELD) }) }


/*
 * Public Functions
 */

void register_make_bigendian(RegisterTable *t, bool bigendian);
RegisterInit register_init(RegisterTable *t);
RegisterAccess register_user_init(RegisterTable *t, registerCallback f);

RegisterAccess reg_mem_read(const RegisterArea *a, RegisterAtom *dest,
                            RegisterOffset offset, RegisterOffset n);
RegisterAccess reg_mem_write(RegisterArea *a, const RegisterAtom *src,
                             RegisterOffset offset, RegisterOffset n);

RegisterAccess register_set(RegisterTable *t, RegisterHandle idx,
                            RegisterValue v);
RegisterAccess register_set_unsafe(RegisterTable *t, RegisterHandle idx,
                                   RegisterValue v);
RegisterAccess register_get(RegisterTable *t, RegisterHandle idx,
                            RegisterValue *v);

RegisterAccess register_bit_set(RegisterTable *t, RegisterHandle idx,
                                RegisterValue v);
RegisterAccess register_bit_clear(RegisterTable *t, RegisterHandle idx,
                                  RegisterValue v);

RegisterAccess register_default(RegisterTable *t, RegisterHandle idx,
                                RegisterValue *v);
RegisterAccess register_block_read(RegisterTable *t, RegisterAddress addr,
                                   RegisterOffset n, RegisterAtom *buf);
RegisterAccess register_block_write(RegisterTable *t, RegisterAddress addr,
                                    RegisterOffset n, RegisterAtom *buf);

RegisterAccess register_block_read_unsafe(RegisterTable *t,
                                          RegisterAddress addr,
                                          RegisterOffset n,
                                          RegisterAtom *buf);
RegisterAccess register_block_write_unsafe(RegisterTable *t,
                                           RegisterAddress addr,
                                           RegisterOffset n,
                                           RegisterAtom *buf);

RegisterAccess register_block_touches_hole(RegisterTable *t,
                                           RegisterAddress addr,
                                           RegisterOffset n);
RegisterAccess register_set_from_hexstr(RegisterTable *t,
                                        RegisterAddress start,
                                        const char *str, size_t n);
RegisterAccess register_sanitise(RegisterTable *t);

RegisterEntry *register_get_entry(const RegisterTable *t, RegisterHandle r);
size_t register_entry_size(const RegisterEntry *e);

RegisterAccess register_mcopy(RegisterTable *t, AreaHandle dst, AreaHandle src);
bool register_value_compare(const RegisterValue *a, const RegisterValue *b);
RegisterAccess register_compare(
    RegisterTable *t, RegisterHandle a, RegisterHandle b);

RegisterAccess register_foreach_in(RegisterTable *t, RegisterAddress addr,
                                   RegisterOffset off, registerCallback f,
                                   void *arg);

/* Size lookup in RegisterAtom units */
extern const size_t rds_size[];

/* reg_data accessor helpers */

static inline RegisterFlags
reg_entry_get_validator_type(const RegisterEntry *e)
{
    return e->type_flags & REG_FLAG_VAL_MASK;
}

/**
 * Compute the byte offset of a flag's data within reg_data.
 *
 * Default value (native size) is always at offset 0. Remaining fields
 * are laid out in flag bit order (low bits first). Each flag contributes
 * a known size. All reg_data compound literals are packed structs.
 */
static inline size_t
reg_data_offset(const RegisterEntry *e, uint8_t flag)
{
    assert(e->reg_data != NULL);
    if (flag == 0) {
        return 0;
    }

    size_t val_sz = rds_size[e->type] * sizeof(RegisterAtom);
    size_t off = val_sz; /* skip default (always first) */

    /* Walk bits below the requested flag, sum their sizes.
     * All reg_data structs are packed, so no alignment padding. */
    for (uint8_t bit = 1; bit < flag; bit <<= 1) {
        if (!(e->type_flags & bit)) {
            continue;
        }
        switch (bit) {
        case REG_FLAG_VAL_FAIL:
            break; /* no data */
        case REG_FLAG_VAL_MIN:
        case REG_FLAG_VAL_MAX:
            off += val_sz;
            break;
        case REG_FLAG_VAL_CALLBACK:
            off += sizeof(validatorFunction);
            break;
        case REG_FLAG_FIELD_OFFSET:
            off += sizeof(uint16_t);
            break;
        case REG_FLAG_USER_PTR:
            off += sizeof(void *);
            break;
        default:
            break;
        }
    }

    return off;
}

static inline RegisterValueU
reg_entry_get_default(const RegisterEntry *e)
{
    RegisterValueU v = {0};
    if (e->reg_data != NULL) {
        size_t sz = rds_size[e->type] * sizeof(RegisterAtom);
        memcpy(&v, e->reg_data, sz);
    }
    return v;
}

static inline RegisterValueU
reg_entry_get_min(const RegisterEntry *e)
{
    assert(e->type_flags & REG_FLAG_VAL_MIN);
    RegisterValueU v = {0};
    size_t sz = rds_size[e->type] * sizeof(RegisterAtom);
    memcpy(&v, (const uint8_t *)e->reg_data + reg_data_offset(e, REG_FLAG_VAL_MIN), sz);
    return v;
}

static inline RegisterValueU
reg_entry_get_max(const RegisterEntry *e)
{
    assert(e->type_flags & REG_FLAG_VAL_MAX);
    RegisterValueU v = {0};
    size_t sz = rds_size[e->type] * sizeof(RegisterAtom);
    memcpy(&v, (const uint8_t *)e->reg_data + reg_data_offset(e, REG_FLAG_VAL_MAX), sz);
    return v;
}

static inline validatorFunction
reg_entry_get_cb(const RegisterEntry *e)
{
    assert(e->type_flags & REG_FLAG_VAL_CALLBACK);
    validatorFunction cb;
    memcpy(&cb, (const uint8_t *)e->reg_data + reg_data_offset(e, REG_FLAG_VAL_CALLBACK), sizeof(cb));
    return cb;
}

static inline uint16_t
reg_entry_get_field_offset(const RegisterEntry *e)
{
    assert(e->type_flags & REG_FLAG_FIELD_OFFSET);
    uint16_t v;
    memcpy(&v, (const uint8_t *)e->reg_data + reg_data_offset(e, REG_FLAG_FIELD_OFFSET), sizeof(v));
    return v;
}

static inline void *
reg_entry_get_user(const RegisterEntry *e)
{
    if (!(e->type_flags & REG_FLAG_USER_PTR)) {
        return NULL;
    }
    void *v;
    memcpy(&v, (const uint8_t *)e->reg_data + reg_data_offset(e, REG_FLAG_USER_PTR), sizeof(v));
    return v;
}

/* Existing public inline helpers */

static inline RegisterAddress
register_address(RegisterTable *t, RegisterHandle reg)
{
    return t->entry[reg].address;
}

static inline RegisterArea*
register_area(RegisterTable *t, RegisterHandle reg)
{
    return t->entry[reg].area;
}

static inline RegisterOffset
register_offset(RegisterTable *t, RegisterHandle reg)
{
    return t->entry[reg].offset;
}

static inline char*
register_name(RegisterTable *t, RegisterHandle reg)
{
    return t->entry[reg].name;
}

static inline void
register_touch(RegisterTable *t, RegisterHandle reg)
{
    BIT_SET(t->entry[reg].flags, REG_EF_TOUCHED);
}

static inline void
register_untouch(RegisterTable *t, RegisterHandle reg)
{
    BIT_CLEAR(t->entry[reg].flags, REG_EF_TOUCHED);
}

static inline bool
register_was_touched(RegisterTable *t, RegisterHandle reg)
{
    return BIT_ISSET(t->entry[reg].flags, REG_EF_TOUCHED);
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* INC_UFW_REGISTER_TABLE_H */
