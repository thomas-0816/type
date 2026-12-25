#ifndef TYPE_INTERNAL_H
#define TYPE_INTERNAL_H

#include "php.h"
#include "php_type.h"
#include "ext/standard/info.h"
#include "zend_attributes.h"
#include "zend_exceptions.h"
#include "zend_interfaces.h"
#include "zend_observer.h"
#include "zend_smart_str.h"
#include "zend_vm_opcodes.h"

static zend_always_inline const char *php_type_zval_value_name(const zval *value)
{
#if PHP_VERSION_ID >= 80300
    return zend_zval_value_name(value);
#else
    switch (Z_TYPE_P(value)) {
        case IS_TRUE:
            return "true";
        case IS_FALSE:
            return "false";
        case IS_NULL:
            return "null";
        default:
            return zend_zval_type_name(value);
    }
#endif
}

/* -------------------------------------------------------------------------
 * Module globals / caches
 * ------------------------------------------------------------------------- */

ZEND_BEGIN_MODULE_GLOBALS(type)
    HashTable type_cache;   /* type expression string -> php_type_compiled* */
    HashTable prop_cache;   /* zend_property_info* -> php_prop_rule* */
    HashTable temp_props;   /* temporary zval address -> php_temp_prop* */
    HashTable byref_args;   /* zend_reference* -> php_byref_arg* */
    bool caches_initialized;
    uint64_t cache_hits;
    uint64_t cache_misses;
    uint64_t prop_cache_hits;
    uint64_t prop_cache_misses;
ZEND_END_MODULE_GLOBALS(type)

ZEND_EXTERN_MODULE_GLOBALS(type)
#define TYPEG(v) ZEND_MODULE_GLOBALS_ACCESSOR(type, v)

/* -------------------------------------------------------------------------
 * Type AST
 * ------------------------------------------------------------------------- */

typedef enum {
    PHP_TYPE_KIND_NAMED = 1,
    PHP_TYPE_KIND_ARRAY,
    PHP_TYPE_KIND_UNION,
    PHP_TYPE_KIND_INTERSECTION
} php_type_kind;

typedef enum {
    PHP_TYPE_BUILTIN_CLASS = 0,
    PHP_TYPE_BUILTIN_INT,
    PHP_TYPE_BUILTIN_FLOAT,
    PHP_TYPE_BUILTIN_STRING,
    PHP_TYPE_BUILTIN_BOOL,
    PHP_TYPE_BUILTIN_TRUE,
    PHP_TYPE_BUILTIN_FALSE,
    PHP_TYPE_BUILTIN_NULL,
    PHP_TYPE_BUILTIN_VOID,
    PHP_TYPE_BUILTIN_NEVER,
    PHP_TYPE_BUILTIN_ARRAY,
    PHP_TYPE_BUILTIN_OBJECT,
    PHP_TYPE_BUILTIN_CALLABLE,
    PHP_TYPE_BUILTIN_ITERABLE,
    PHP_TYPE_BUILTIN_MIXED,
    PHP_TYPE_BUILTIN_RESOURCE,
    PHP_TYPE_BUILTIN_SCALAR,
    PHP_TYPE_BUILTIN_NUMERIC,
    PHP_TYPE_BUILTIN_SELF,
    PHP_TYPE_BUILTIN_STATIC,
    PHP_TYPE_BUILTIN_PARENT,
    PHP_TYPE_BUILTIN_LITERAL,
    PHP_TYPE_BUILTIN_POSITIVE_INT,
    PHP_TYPE_BUILTIN_NON_EMPTY_STRING,
    PHP_TYPE_BUILTIN_CLASS_STRING,
    PHP_TYPE_BUILTIN_NEGATIVE_INT,
    PHP_TYPE_BUILTIN_POSITIVE_FLOAT,
    PHP_TYPE_BUILTIN_NEGATIVE_FLOAT,
    PHP_TYPE_BUILTIN_FINITE_FLOAT,
    PHP_TYPE_BUILTIN_ARRAY_KEY_INT,
    PHP_TYPE_BUILTIN_ARRAY_KEY_STRING,
    PHP_TYPE_BUILTIN_NON_EMPTY_ARRAY
} php_type_builtin;

typedef struct _php_type_node php_type_node;

struct _php_type_node {
    uint8_t kind;
    uint8_t builtin;
    zend_string *name;          /* class name (lowercase) or string literal value */
    php_type_node *child;       /* ARRAY element type */
    php_type_node **children;   /* UNION / INTERSECTION members */
    uint32_t count;
};

typedef struct {
    zend_string *expr;
    php_type_node *node;
} php_type_compiled;

typedef struct {
    php_type_compiled *compiled;
} php_prop_rule;

/* -------------------------------------------------------------------------
 * Runtime type validation state
 * ------------------------------------------------------------------------- */

typedef struct {
    char path[256];
    uint32_t path_len;
    uint32_t leaf_depth;
    bool has_leaf;
    char leaf_type[128];
} php_validate_ctx;

#define PHP_VALIDATE_CACHE_SIZE 16

typedef struct _php_validate_path {
    const struct _php_validate_path *parent;
    zend_ulong index;
    zend_string *key;
} php_validate_path;

typedef struct {
    const HashTable *ht;
    const php_type_node *node;
} php_validate_cache_entry;

typedef struct {
    php_validate_cache_entry entries[PHP_VALIDATE_CACHE_SIZE];
    uint32_t count;
} php_validate_cache;

/* -------------------------------------------------------------------------
 * Temporary property-write tracking
 * ------------------------------------------------------------------------- */

typedef struct {
    bool is_string;
    bool is_append;
    zend_long index;
    zend_string *key;
} php_dim_key;

typedef struct {
    zend_execute_data *frame;
    zend_object *object;
    zend_property_info *prop_info;
    php_dim_key *path;
    uint32_t path_count;
    zval snapshot;
    bool has_snapshot;
} php_temp_prop;

typedef struct {
    zend_execute_data *call;
    zend_object *object;
    zend_property_info *prop_info;
    php_dim_key *path;
    uint32_t path_count;
    zval original;
    bool has_original;
    zval value;
} php_byref_arg;

typedef enum {
    PHP_TYPE_SIM_VALID = 0,
    PHP_TYPE_SIM_INVALID,
    PHP_TYPE_SIM_SKIP,
    PHP_TYPE_SIM_ERROR
} php_type_sim_result;

/* -------------------------------------------------------------------------
 * AST / parser / caches
 * ------------------------------------------------------------------------- */

void php_type_node_free(php_type_node *node);
void php_type_compiled_dtor(zval *zv);
void php_prop_rule_dtor(zval *zv);
php_type_node *php_type_parse(zend_string *expr);
php_type_compiled *php_type_get_compiled_miss(zend_string *expr);

static inline php_type_compiled *php_type_get_compiled(zend_string *expr)
{
    if (!TYPEG(caches_initialized)) {
        return NULL;
    }

    php_type_compiled *compiled = zend_hash_str_find_ptr(&TYPEG(type_cache),
        ZSTR_VAL(expr), ZSTR_LEN(expr));
    if (compiled) {
        TYPEG(cache_hits)++;
        return compiled;
    }

    return php_type_get_compiled_miss(expr);
}

/* -------------------------------------------------------------------------
 * Validation and property rules
 * ------------------------------------------------------------------------- */

bool php_type_validate_zval(
    php_type_compiled *compiled,
    const zval *value,
    zend_class_entry *scope,
    php_validate_ctx *ctx);

void php_validate_path_render(
    php_validate_ctx *ctx,
    const php_validate_path *path);
void php_validate_path_render_extra(
    php_validate_ctx *ctx,
    const php_validate_path *path,
    zend_ulong index,
    zend_string *key);
bool php_validate_cache_contains(
    const php_validate_cache *cache,
    const HashTable *ht,
    const php_type_node *node);
void php_validate_cache_insert(
    php_validate_cache *cache,
    const HashTable *ht,
    const php_type_node *node);

php_prop_rule *php_get_property_rule_miss(
    zend_property_info *prop_info,
    zend_ulong key);

static inline php_prop_rule *php_get_property_rule(zend_property_info *prop_info)
{
    if (!TYPEG(caches_initialized) || !prop_info || !prop_info->attributes) {
        return NULL;
    }

    zend_ulong key = (zend_ulong)(uintptr_t)prop_info;
    php_prop_rule *rule = zend_hash_index_find_ptr(&TYPEG(prop_cache), key);
    if (rule) {
        TYPEG(prop_cache_hits)++;
        return rule;
    }

    return php_get_property_rule_miss(prop_info, key);
}

void php_throw_property_type_error(
    zend_property_info *prop_info,
    php_type_compiled *compiled,
    const zval *value,
    php_validate_ctx *ctx);
void php_throw_property_reference_error(
    zend_property_info *prop_info,
    php_type_compiled *compiled);
void php_throw_property_reference_error_at(
    zend_property_info *prop_info,
    php_type_compiled *compiled,
    php_temp_prop *temp);

/* -------------------------------------------------------------------------
 * Temporary property state and array helpers
 * ------------------------------------------------------------------------- */

void php_temp_prop_dtor(zval *zv);
void php_byref_arg_dtor(zval *zv);
bool php_type_temp_capture_snapshot(php_temp_prop *temp);
bool php_type_chain_targets_byref_arg(const zend_op *opline, zend_execute_data *execute_data);
bool php_type_byref_prepare(
    zend_execute_data *execute_data,
    zval *slot,
    php_temp_prop *temp);
void php_type_byref_finalize_call(zend_execute_data *execute_data);
void php_type_byref_cleanup_entered_call(zend_execute_data *execute_data);

static inline php_temp_prop *php_temp_prop_find(const zval *var, zend_execute_data *frame)
{
    php_temp_prop *temp = zend_hash_index_find_ptr(&TYPEG(temp_props),
        (zend_ulong)(uintptr_t)var);
    if (temp && temp->frame != frame) {
        return NULL;
    }
    return temp;
}

static inline void php_temp_prop_remove(const zval *var)
{
    zend_hash_index_del(&TYPEG(temp_props), (zend_ulong)(uintptr_t)var);
}

void php_temp_prop_replace(
    zend_execute_data *frame,
    zval *result_var,
    zend_object *object,
    zend_property_info *prop_info,
    php_temp_prop *source,
    const php_dim_key *extra_key);

static inline bool php_temp_prop_has_append(const php_temp_prop *temp)
{
    if (!temp) {
        return false;
    }
    for (uint32_t i = 0; i < temp->path_count; i++) {
        if (temp->path[i].is_append) {
            return true;
        }
    }
    return false;
}

static inline bool php_extract_dim_key(zval *dim, php_dim_key *out)
{
    if (!dim) {
        return false;
    }
    while (Z_ISREF_P(dim)) {
        dim = Z_REFVAL_P(dim);
    }

    memset(out, 0, sizeof(*out));
    if (Z_TYPE_P(dim) == IS_LONG) {
        out->is_string = false;
        out->index = Z_LVAL_P(dim);
        return true;
    }
    if (Z_TYPE_P(dim) == IS_STRING) {
        out->is_string = true;
        out->key = Z_STR_P(dim);
        return true;
    }
    return false;
}

static inline zval *php_array_find_dim(HashTable *ht, const php_dim_key *key)
{
    if (key->is_string) {
        return zend_symtable_find(ht, key->key);
    }
    return zend_hash_index_find(ht, (zend_ulong)key->index);
}

static inline void php_array_assign_dim(HashTable *ht, const php_dim_key *key, zval *value)
{
    zval copy;
    ZVAL_COPY_DEREF(&copy, value);
    zval *result;

    if (!key) {
        result = zend_hash_next_index_insert(ht, &copy);
    } else if (key->is_string) {
        result = zend_symtable_update(ht, key->key, &copy);
    } else {
        result = zend_hash_index_update(ht, (zend_ulong)key->index, &copy);
    }

    if (!result) {
        zval_ptr_dtor(&copy);
    }
}

static inline bool php_type_property_has_slot(const zend_property_info *prop_info)
{
    if (!prop_info) {
        return false;
    }
#if PHP_VERSION_ID >= 80400
    if (prop_info->flags & ZEND_ACC_VIRTUAL) {
        return false;
    }
    if (prop_info->hooks != NULL) {
        return false;
    }
    if (prop_info->offset == ZEND_VIRTUAL_PROPERTY_OFFSET) {
        return false;
    }
#endif
    return true;
}

static inline bool php_type_ref_has_property_source(
    zend_reference *ref,
    const zend_property_info *prop_info)
{
    if (!ZEND_REF_HAS_TYPE_SOURCES(ref)) {
        return false;
    }
    zend_property_info *source;
    ZEND_REF_FOREACH_TYPE_SOURCES(ref, source) {
        if (source == prop_info) {
            return true;
        }
    } ZEND_REF_FOREACH_TYPE_SOURCES_END();
    return false;
}

static inline void php_type_unwrap_property_slot(
    zend_object *object,
    zend_property_info *prop_info)
{
    if (!object || !prop_info || !php_type_property_has_slot(prop_info)) {
        return;
    }
    zval *slot = OBJ_PROP(object, prop_info->offset);
    if (!Z_ISREF_P(slot)) {
        return;
    }
    zend_reference *ref = Z_REF_P(slot);
    if (php_type_ref_has_property_source(ref, prop_info)) {
        ZEND_REF_DEL_TYPE_SOURCE(ref, prop_info);
    }
    zval copy;
    ZVAL_COPY_DEREF(&copy, slot);
    zval_ptr_dtor(slot);
    ZVAL_COPY_VALUE(slot, &copy);
}

bool php_type_prepare_property_work(
    zend_property_info *prop_info,
    php_temp_prop *temp,
    zval *work);
HashTable *php_type_walk_create(zval *work, php_dim_key *keys, uint32_t count);

/* -------------------------------------------------------------------------
 * Operation simulation
 * ------------------------------------------------------------------------- */

php_type_sim_result php_type_simulate_dim_write(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    zval *new_value,
    zval *dim,
    php_validate_ctx *ctx);
php_type_sim_result php_type_prepare_binary_result(
    uint32_t opcode,
    zval *lhs,
    zval *rhs,
    zval *out);
php_type_sim_result php_type_simulate_dim_op(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    uint32_t opcode,
    zval *rhs,
    zval *dim,
    php_validate_ctx *ctx);
php_type_sim_result php_type_simulate_dim_unary(
    zend_property_info *prop_info,
    php_prop_rule *rule,
    php_temp_prop *temp,
    bool increment,
    php_validate_ctx *ctx);

/* -------------------------------------------------------------------------
 * Opcode support and handlers
 * ------------------------------------------------------------------------- */

static inline bool php_type_call_sends_by_ref(zend_execute_data *execute_data)
{
    zend_execute_data *call = execute_data ? EX(call) : NULL;
    return call && (ZEND_CALL_INFO(call) & ZEND_CALL_SEND_ARG_BY_REF) != 0;
}

static inline zval *php_type_op_zval(
    const zend_op *opline,
    uint8_t op_type,
    znode_op node,
    zend_execute_data *execute_data)
{
    switch (op_type) {
        case IS_CONST:
            return RT_CONSTANT(opline, node);
        case IS_CV:
        case IS_VAR:
        case IS_TMP_VAR:
            return EX_VAR(node.var);
        default:
            return NULL;
    }
}

static inline zend_object *php_type_object_from_op(
    const zend_op *opline,
    zend_execute_data *execute_data)
{
    zval *object;

    if (opline->op1_type == IS_UNUSED) {
        object = &execute_data->This;
        if (Z_TYPE_P(object) != IS_OBJECT) {
            return NULL;
        }
        return Z_OBJ_P(object);
    }

    object = php_type_op_zval(opline, opline->op1_type, opline->op1, execute_data);
    if (!object) {
        return NULL;
    }
    while (Z_ISREF_P(object)) {
        object = Z_REFVAL_P(object);
    }
    if (Z_TYPE_P(object) != IS_OBJECT) {
        return NULL;
    }
    return Z_OBJ_P(object);
}

static inline zend_string *php_type_property_name_from_op(
    const zend_op *opline,
    zend_execute_data *execute_data)
{
    zval *name = php_type_op_zval(opline, opline->op2_type, opline->op2, execute_data);
    if (!name) {
        return NULL;
    }
    while (Z_ISREF_P(name)) {
        name = Z_REFVAL_P(name);
    }
    if (Z_TYPE_P(name) != IS_STRING) {
        return NULL;
    }
    return Z_STR_P(name);
}

static inline zend_property_info *php_type_find_property_for_object(
    zend_object *object,
    zend_string *name)
{
    zend_class_entry *ce = object->ce;

    zend_property_info *prop_info = zend_hash_find_ptr(&ce->properties_info, name);
    if (!prop_info) {
        prop_info = zend_get_property_info(ce, name, 1);
    }
    if (!prop_info || (prop_info->flags & ZEND_ACC_STATIC)) {
        return NULL;
    }
    return prop_info;
}

bool php_type_validate_property_assignment(
    zend_execute_data *execute_data,
    const zend_op *opline,
    zval *value);

/* Free temporary operands consumed by the original VM handler when a custom
 * handler rejects the operation early or bypasses it. Call only on cold/error
 * paths after updating any result slot the exception cleanup expects. */
void php_type_free_skipped_operands(
    const zend_op *opline,
    zend_execute_data *execute_data);

/* A user opcode handler that throws before the original handler runs must
 * leave the opcode result slot initialized: ZEND_HANDLE_EXCEPTION destroys
 * VAR/TMP results of the throwing opcode before unwinding. */
static inline void php_type_undef_result(const zend_op *opline, zend_execute_data *execute_data)
{
    if (opline && (opline->result_type & (IS_VAR | IS_TMP_VAR))) {
        ZVAL_UNDEF(EX_VAR(opline->result.var));
    }
}

static inline zval *php_type_op_slot(
    const zend_op *opline,
    uint8_t op_type,
    znode_op node,
    zend_execute_data *execute_data)
{
    (void)opline;
    (void)execute_data;
    switch (op_type) {
        case IS_CV:
        case IS_VAR:
        case IS_TMP_VAR:
            return EX_VAR(node.var);
        default:
            return NULL;
    }
}

int php_type_op_assign_obj(zend_execute_data *execute_data);
int php_type_op_assign_obj_ref(zend_execute_data *execute_data);
int php_type_op_assign_obj_op(zend_execute_data *execute_data);
int php_type_op_assign_dim(zend_execute_data *execute_data);
int php_type_op_assign_dim_op(zend_execute_data *execute_data);
int php_type_op_assign_ref(zend_execute_data *execute_data);
int php_type_op_fetch_obj_w(zend_execute_data *execute_data);
int php_type_op_fetch_dim_w(zend_execute_data *execute_data);
int php_type_op_forbid_ref(zend_execute_data *execute_data);
int php_type_op_array_element(zend_execute_data *execute_data);
int php_type_op_fetch_obj_func_arg(zend_execute_data *execute_data);
int php_type_op_fetch_dim_func_arg(zend_execute_data *execute_data);
int php_type_op_unary(zend_execute_data *execute_data);
int php_type_op_unary_obj(zend_execute_data *execute_data);
int php_type_op_clear_slot(zend_execute_data *execute_data);
int php_type_op_do_call(zend_execute_data *execute_data);

/* -------------------------------------------------------------------------
 * Function / method observer
 * ------------------------------------------------------------------------- */

zend_observer_fcall_handlers php_type_observer_init(zend_execute_data *execute_data);

#endif
