#include "type_internal.h"

/* Temporary property write tracking and array work copies. */

/* -------------------------------------------------------------------------
 * Property write opcode handlers
 * ------------------------------------------------------------------------- */

static inline void php_temp_prop_free(php_temp_prop *temp)
{
    if (!temp) {
        return;
    }
    if (temp->object) {
        OBJ_RELEASE(temp->object);
    }
    for (uint32_t i = 0; i < temp->path_count; i++) {
        if (temp->path[i].is_string && temp->path[i].key) {
            zend_string_release(temp->path[i].key);
        }
    }
    if (temp->path) {
        efree(temp->path);
    }
    efree(temp);
}

void php_temp_prop_dtor(zval *zv)
{
    php_temp_prop_free(Z_PTR_P(zv));
}

void php_temp_prop_replace(
    zend_execute_data *frame,
    zval *result_var,
    zend_object *object,
    zend_property_info *prop_info,
    php_temp_prop *source,
    const php_dim_key *extra_key)
{
    if (!object || !prop_info) {
        php_temp_prop_remove(result_var);
        return;
    }

    php_temp_prop *temp = ecalloc(1, sizeof(php_temp_prop));
    temp->frame = frame;
    temp->object = object;
    GC_ADDREF(object);
    temp->prop_info = prop_info;

    uint32_t base_count = source ? source->path_count : 0;
    uint32_t new_count = base_count + (extra_key ? 1 : 0);
    if (new_count > 0) {
        temp->path = safe_emalloc(new_count, sizeof(php_dim_key), 0);
        for (uint32_t i = 0; i < base_count; i++) {
            temp->path[i] = source->path[i];
            if (temp->path[i].is_string && temp->path[i].key) {
                temp->path[i].key = zend_string_copy(temp->path[i].key);
            }
        }
        if (extra_key) {
            temp->path[base_count] = *extra_key;
            if (temp->path[base_count].is_string && temp->path[base_count].key) {
                temp->path[base_count].key = zend_string_copy(temp->path[base_count].key);
            }
        }
        temp->path_count = new_count;
    }

    php_temp_prop_remove(result_var);
    zend_hash_index_add_ptr(&TYPEG(temp_props),
        (zend_ulong)(uintptr_t)result_var, temp);
}

typedef struct {
    HashTable *tables[128];
    uint32_t count;
} php_copy_ctx;

static bool php_type_deep_copy(zval *dst, const zval *src, php_copy_ctx *cc, uint32_t depth)
{
    while (Z_ISREF_P(src)) {
        src = Z_REFVAL_P(src);
    }

    if (Z_TYPE_P(src) == IS_ARRAY) {
        if (depth >= 128) {
            return false;
        }
        HashTable *ht = Z_ARRVAL_P(src);
        for (uint32_t i = 0; i < cc->count; i++) {
            if (cc->tables[i] == ht) {
                return false;
            }
        }
        cc->tables[cc->count++] = ht;
        array_init_size(dst, zend_hash_num_elements(ht));

        zend_ulong idx;
        zend_string *key;
        zval *val;
        ZEND_HASH_FOREACH_KEY_VAL(ht, idx, key, val) {
            zval elem;
            if (!php_type_deep_copy(&elem, val, cc, depth + 1)) {
                zval_ptr_dtor(dst);
                cc->count--;
                return false;
            }
            if (key) {
                zend_hash_add_new(Z_ARRVAL_P(dst), key, &elem);
            } else {
                zend_hash_index_add_new(Z_ARRVAL_P(dst), idx, &elem);
            }
        } ZEND_HASH_FOREACH_END();
        Z_ARRVAL_P(dst)->nNextFreeElement = ht->nNextFreeElement;
        cc->count--;
        return true;
    }

    ZVAL_COPY_DEREF(dst, (zval *)src);
    return true;
}

bool php_type_prepare_property_work(
    zend_property_info *prop_info,
    php_temp_prop *temp,
    zval *work)
{
    if (!php_type_property_has_slot(prop_info)) {
        return false;
    }
    zval *slot = OBJ_PROP(temp->object, prop_info->offset);
    while (Z_ISREF_P(slot)) {
        slot = Z_REFVAL_P(slot);
    }

    if (Z_TYPE_P(slot) == IS_ARRAY) {
        php_copy_ctx cc;
        cc.count = 0;
        return php_type_deep_copy(work, slot, &cc, 0);
    }
    if (Z_TYPE_P(slot) == IS_NULL || Z_TYPE_P(slot) == IS_FALSE) {
        array_init(work);
        return true;
    }
    return false;
}

HashTable *php_type_walk_create(zval *work, php_dim_key *keys, uint32_t count)
{
    zval *current = work;

    for (uint32_t i = 0; i < count; i++) {
        if (Z_TYPE_P(current) != IS_ARRAY) {
            return NULL;
        }
        HashTable *ht = Z_ARRVAL_P(current);
        zval *child = php_array_find_dim(ht, &keys[i]);

        if (!child) {
            zval created;
            array_init(&created);
            php_array_assign_dim(ht, &keys[i], &created);
            zval_ptr_dtor(&created);
            child = php_array_find_dim(ht, &keys[i]);
            if (!child) {
                return NULL;
            }
        }

        while (Z_ISREF_P(child)) {
            child = Z_REFVAL_P(child);
        }

        if (Z_TYPE_P(child) != IS_ARRAY) {
            if (Z_TYPE_P(child) == IS_NULL || Z_TYPE_P(child) == IS_FALSE) {
                zval_ptr_dtor(child);
                array_init(child);
            } else {
                return NULL;
            }
        }
        current = child;
    }

    return Z_TYPE_P(current) == IS_ARRAY ? Z_ARRVAL_P(current) : NULL;
}
