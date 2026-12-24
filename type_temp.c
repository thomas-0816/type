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
    if (temp->has_snapshot) {
        zval_ptr_dtor(&temp->snapshot);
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

    if (source && source->has_snapshot) {
        ZVAL_COPY_VALUE(&temp->snapshot, &source->snapshot);
        temp->has_snapshot = true;
        source->has_snapshot = false;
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

static bool php_type_copy_work_value(const zval *src, zval *work)
{
    while (Z_ISREF_P(src)) {
        src = Z_REFVAL_P(src);
    }
    if (Z_TYPE_P(src) == IS_ARRAY) {
        php_copy_ctx cc;
        cc.count = 0;
        return php_type_deep_copy(work, src, &cc, 0);
    }
    if (Z_TYPE_P(src) == IS_NULL || Z_TYPE_P(src) == IS_FALSE) {
        array_init(work);
        return true;
    }
    return false;
}

bool php_type_temp_capture_snapshot(php_temp_prop *temp)
{
    if (!temp || temp->has_snapshot || !temp->object || !temp->prop_info ||
        !php_type_property_has_slot(temp->prop_info)) {
        return false;
    }
    zval *slot = OBJ_PROP(temp->object, temp->prop_info->offset);
    while (Z_ISREF_P(slot)) {
        slot = Z_REFVAL_P(slot);
    }
    if (Z_TYPE_P(slot) == IS_UNDEF) {
        ZVAL_NULL(&temp->snapshot);
    } else {
        php_copy_ctx cc;
        cc.count = 0;
        if (!php_type_deep_copy(&temp->snapshot, slot, &cc, 0)) {
            return false;
        }
    }
    temp->has_snapshot = true;
    return true;
}

bool php_type_chain_targets_byref_arg(const zend_op *opline, zend_execute_data *execute_data)
{
    if (!opline) {
        return false;
    }
    const zend_op *next = opline + 1;
    for (int i = 0; i < 64; i++, next++) {
        switch (next->opcode) {
            case ZEND_FETCH_DIM_W:
            case ZEND_FETCH_DIM_FUNC_ARG:
            case ZEND_FETCH_OBJ_W:
            case ZEND_FETCH_OBJ_FUNC_ARG:
                continue;
            case ZEND_SEND_REF:
                return true;
            case ZEND_SEND_FUNC_ARG:
                return php_type_call_sends_by_ref(execute_data);
            default:
                return false;
        }
    }
    return false;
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

/* -------------------------------------------------------------------------
 * By-reference call arguments
 * ------------------------------------------------------------------------- */

static void php_byref_arg_free(php_byref_arg *arg)
{
    if (!arg) {
        return;
    }
    if (arg->object) {
        OBJ_RELEASE(arg->object);
    }
    if (arg->path) {
        for (uint32_t i = 0; i < arg->path_count; i++) {
            if (arg->path[i].is_string && arg->path[i].key) {
                zend_string_release(arg->path[i].key);
            }
        }
        efree(arg->path);
    }
    if (arg->has_original) {
        zval_ptr_dtor(&arg->original);
    }
    zval_ptr_dtor(&arg->value);
    efree(arg);
}

static bool php_byref_same_path(const php_byref_arg *arg, const php_temp_prop *temp)
{
    if (arg->path_count != temp->path_count) {
        return false;
    }
    for (uint32_t i = 0; i < arg->path_count; i++) {
        const php_dim_key *a = &arg->path[i];
        const php_dim_key *b = &temp->path[i];
        if (a->is_append != b->is_append || a->is_string != b->is_string) {
            return false;
        }
        if (a->is_string) {
            if (!zend_string_equals(a->key, b->key)) {
                return false;
            }
        } else if (a->index != b->index) {
            return false;
        }
    }
    return true;
}

static bool php_type_byref_ref_in_call(php_byref_arg *arg, zend_execute_data *call)
{
    if (!arg || !call || arg->call != call || Z_TYPE(arg->value) != IS_REFERENCE) {
        return false;
    }
    zend_reference *ref = Z_REF_P(&arg->value);
    uint32_t num_args = ZEND_CALL_NUM_ARGS(call);
    for (uint32_t i = 0; i < num_args; i++) {
        zval *slot = ZEND_CALL_ARG(call, i + 1);
        if (slot && Z_TYPE_P(slot) == IS_REFERENCE && Z_REF_P(slot) == ref) {
            /* A freed call frame may leave stale IS_REFERENCE bits in reused
             * argument slots; only a live slot contributes a reference count. */
            return GC_REFCOUNT(ref) > 1;
        }
    }
    return false;
}

static bool php_type_byref_call_is_active(
    const zend_execute_data *target,
    const zend_execute_data *root)
{
    for (const zend_execute_data *frame = root; frame; frame = frame->prev_execute_data) {
        if (frame == target) {
            return true;
        }
        for (const zend_execute_data *call = frame->call; call; call = call->prev_execute_data) {
            if (call == target) {
                return true;
            }
        }
    }
    return false;
}

static void php_type_byref_cleanup_stale(const zend_execute_data *root)
{
    uint32_t count = zend_hash_num_elements(&TYPEG(byref_args));
    if (count == 0 || !root) {
        return;
    }

    zend_execute_data *current_call = root->call;
    zend_ulong *keys = safe_emalloc(count, sizeof(zend_ulong), 0);
    uint32_t matches = 0;
    zend_ulong key;
    zend_string *str;
    php_byref_arg *arg;
    ZEND_HASH_FOREACH_KEY_PTR(&TYPEG(byref_args), key, str, arg) {
        bool active;
        if (current_call && arg->call == current_call) {
            active = php_type_byref_ref_in_call(arg, current_call);
        } else {
            active = php_type_byref_call_is_active(arg->call, root);
        }
        if (!active) {
            keys[matches++] = key;
        }
    } ZEND_HASH_FOREACH_END();
    (void)str;

    for (uint32_t i = 0; i < matches; i++) {
        zend_hash_index_del(&TYPEG(byref_args), keys[i]);
    }
    efree(keys);
}

void php_type_byref_cleanup_entered_call(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized) || !execute_data) {
        return;
    }

    uint32_t count = zend_hash_num_elements(&TYPEG(byref_args));
    if (count == 0) {
        return;
    }

    zend_ulong *keys = safe_emalloc(count, sizeof(zend_ulong), 0);
    uint32_t matches = 0;
    zend_ulong key;
    zend_string *str;
    php_byref_arg *arg;
    ZEND_HASH_FOREACH_KEY_PTR(&TYPEG(byref_args), key, str, arg) {
        if (arg->call == execute_data && !php_type_byref_ref_in_call(arg, execute_data)) {
            keys[matches++] = key;
        }
    } ZEND_HASH_FOREACH_END();
    (void)str;

    for (uint32_t i = 0; i < matches; i++) {
        zend_hash_index_del(&TYPEG(byref_args), keys[i]);
    }
    efree(keys);
}

static php_byref_arg *php_type_byref_find_existing(
    zend_execute_data *call,
    const php_temp_prop *temp)
{
    php_byref_arg *found = NULL;
    php_byref_arg *arg;
    ZEND_HASH_FOREACH_PTR(&TYPEG(byref_args), arg) {
        if (arg->call == call &&
            arg->object == temp->object &&
            arg->prop_info == temp->prop_info &&
            php_byref_same_path(arg, temp)) {
            found = arg;
            break;
        }
    } ZEND_HASH_FOREACH_END();
    return found;
}

void php_byref_arg_dtor(zval *zv)
{
    php_byref_arg_free(Z_PTR_P(zv));
}

static bool php_type_byref_read_value(php_temp_prop *temp, zval *dst)
{
    if (temp->path_count == 0) {
        zval *slot = OBJ_PROP(temp->object, temp->prop_info->offset);
        while (Z_ISREF_P(slot)) {
            slot = Z_REFVAL_P(slot);
        }
        if (Z_TYPE_P(slot) == IS_UNDEF) {
            ZVAL_NULL(dst);
            return true;
        }

        php_copy_ctx cc;
        cc.count = 0;
        return php_type_deep_copy(dst, slot, &cc, 0);
    }

    zval work;
    if (!php_type_prepare_property_work(temp->prop_info, temp, &work)) {
        return false;
    }

    zval *current = &work;
    for (uint32_t i = 0; i < temp->path_count; i++) {
        if (temp->path[i].is_append) {
            zval_ptr_dtor(&work);
            return false;
        }
        while (Z_ISREF_P(current)) {
            current = Z_REFVAL_P(current);
        }
        if (Z_TYPE_P(current) != IS_ARRAY) {
            zval_ptr_dtor(&work);
            return false;
        }
        zval *child = php_array_find_dim(Z_ARRVAL_P(current), &temp->path[i]);
        if (!child) {
            zval_ptr_dtor(&work);
            ZVAL_NULL(dst);
            return true;
        }
        current = child;
    }

    while (Z_ISREF_P(current)) {
        current = Z_REFVAL_P(current);
    }
    if (Z_TYPE_P(current) == IS_UNDEF) {
        ZVAL_NULL(dst);
    } else {
        ZVAL_COPY_DEREF(dst, current);
    }
    zval_ptr_dtor(&work);
    return true;
}

bool php_type_byref_prepare(
    zend_execute_data *execute_data,
    zval *slot,
    php_temp_prop *temp)
{
    if (!TYPEG(caches_initialized) || !execute_data || !slot || !temp) {
        return false;
    }
    if (!temp->object || !temp->prop_info || !php_type_property_has_slot(temp->prop_info)) {
        return false;
    }
    if (php_temp_prop_has_append(temp)) {
        return false;
    }

    zend_execute_data *call = EX(call);
    if (!call || !call->func) {
        return false;
    }
    if (call->func->common.fn_flags & ZEND_ACC_GENERATOR) {
        return false;
    }

    php_type_byref_cleanup_stale(execute_data);
    php_byref_arg *existing = php_type_byref_find_existing(call, temp);
    if (existing) {
        php_type_unwrap_property_slot(temp->object, temp->prop_info);
        if (Z_TYPE_P(slot) != IS_INDIRECT) {
            zval_ptr_dtor(slot);
        }
        ZVAL_INDIRECT(slot, &existing->value);
        return true;
    }

    php_byref_arg *arg = ecalloc(1, sizeof(php_byref_arg));
    arg->call = call;
    arg->object = temp->object;
    GC_ADDREF(arg->object);
    arg->prop_info = temp->prop_info;
    ZVAL_NULL(&arg->value);

    if (temp->path_count > 0) {
        arg->path = safe_emalloc(temp->path_count, sizeof(php_dim_key), 0);
        for (uint32_t i = 0; i < temp->path_count; i++) {
            arg->path[i] = temp->path[i];
            if (arg->path[i].is_string && arg->path[i].key) {
                arg->path[i].key = zend_string_copy(arg->path[i].key);
            }
        }
        arg->path_count = temp->path_count;
    }

    zval copied;
    ZVAL_UNDEF(&copied);
    if (!php_type_byref_read_value(temp, &copied)) {
        php_byref_arg_free(arg);
        return false;
    }
    ZVAL_COPY_VALUE(&arg->value, &copied);
    if (temp->has_snapshot) {
        ZVAL_COPY_VALUE(&arg->original, &temp->snapshot);
        arg->has_original = true;
        temp->has_snapshot = false;
    }
    ZVAL_MAKE_REF_EX(&arg->value, 1);

    zend_reference *ref = Z_REF_P(&arg->value);
    zend_ulong key = (zend_ulong)(uintptr_t)ref;
    if (!zend_hash_index_add_ptr(&TYPEG(byref_args), key, arg)) {
        php_byref_arg_free(arg);
        return false;
    }

    if (Z_TYPE_P(slot) != IS_INDIRECT) {
        zval_ptr_dtor(slot);
    }
    php_type_unwrap_property_slot(temp->object, temp->prop_info);
    ZVAL_INDIRECT(slot, &arg->value);
    return true;
}

static bool php_type_byref_build_candidate(php_byref_arg *arg, zval *candidate)
{
    zval updated;
    ZVAL_COPY_DEREF(&updated, &arg->value);

    if (arg->path_count == 0) {
        ZVAL_COPY_VALUE(candidate, &updated);
        return true;
    }

    zval work;
    if (arg->has_original) {
        if (!php_type_copy_work_value(&arg->original, &work)) {
            zval_ptr_dtor(&updated);
            return false;
        }
    } else {
        php_temp_prop temp;
        memset(&temp, 0, sizeof(temp));
        temp.object = arg->object;
        temp.prop_info = arg->prop_info;
        if (!php_type_prepare_property_work(arg->prop_info, &temp, &work)) {
            zval_ptr_dtor(&updated);
            return false;
        }
    }

    HashTable *parent = php_type_walk_create(&work, arg->path, arg->path_count - 1);
    if (!parent) {
        zval_ptr_dtor(&work);
        zval_ptr_dtor(&updated);
        return false;
    }

    php_dim_key *key = &arg->path[arg->path_count - 1];
    php_dim_key append_key;
    if (key->is_append) {
        memset(&append_key, 0, sizeof(append_key));
        append_key.is_string = false;
        append_key.index = (zend_long)parent->nNextFreeElement;
        key = &append_key;
    }

    php_array_assign_dim(parent, key, &updated);
    zval_ptr_dtor(&updated);
    ZVAL_COPY_VALUE(candidate, &work);
    return true;
}

static void php_type_byref_restore_original(php_byref_arg *arg)
{
    if (!arg->has_original || !arg->object || !arg->prop_info ||
        !php_type_property_has_slot(arg->prop_info)) {
        return;
    }
    php_type_unwrap_property_slot(arg->object, arg->prop_info);
    zval *slot = OBJ_PROP(arg->object, arg->prop_info->offset);
    zval old;
    ZVAL_COPY_VALUE(&old, slot);
    ZVAL_COPY_VALUE(slot, &arg->original);
    arg->has_original = false;
    if (Z_TYPE(old) != IS_UNDEF) {
        zval_ptr_dtor(&old);
    }
}

static bool php_type_byref_commit(php_byref_arg *arg)
{
    if (EG(exception)) {
        return false;
    }

    php_prop_rule *rule = php_get_property_rule(arg->prop_info);
    if (EG(exception)) {
        return false;
    }

    zval candidate;
    ZVAL_UNDEF(&candidate);
    if (!php_type_byref_build_candidate(arg, &candidate)) {
        return false;
    }

    if (rule) {
        php_validate_ctx ctx;
        if (!php_type_validate_zval(rule->compiled, &candidate,
                arg->prop_info->ce, &ctx)) {
            if (!EG(exception)) {
                php_throw_property_type_error(arg->prop_info, rule->compiled, &candidate, &ctx);
            }
            zval_ptr_dtor(&candidate);
            return false;
        }
    }

    if (ZEND_TYPE_IS_SET(arg->prop_info->type) &&
        !zend_verify_property_type(arg->prop_info, &candidate, true)) {
        zval_ptr_dtor(&candidate);
        return false;
    }

    zval *slot = OBJ_PROP(arg->object, arg->prop_info->offset);
    zval old;
    ZVAL_COPY_VALUE(&old, slot);
    ZVAL_COPY_VALUE(slot, &candidate);
    if (Z_TYPE(old) != IS_UNDEF) {
        zval_ptr_dtor(&old);
    }
    return true;
}

void php_type_byref_finalize_call(zend_execute_data *execute_data)
{
    if (!TYPEG(caches_initialized) || !execute_data) {
        return;
    }

    uint32_t count = zend_hash_num_elements(&TYPEG(byref_args));
    if (count == 0) {
        return;
    }

    zend_ulong *keys = safe_emalloc(count, sizeof(zend_ulong), 0);
    uint32_t matches = 0;
    zend_ulong key;
    zend_string *str;
    php_byref_arg *arg;
    ZEND_HASH_FOREACH_KEY_PTR(&TYPEG(byref_args), key, str, arg) {
        if (arg->call == execute_data) {
            keys[matches++] = key;
        }
    } ZEND_HASH_FOREACH_END();
    (void)str;

    for (uint32_t i = 0; i < matches; i++) {
        arg = zend_hash_index_find_ptr(&TYPEG(byref_args), keys[i]);
        if (!arg) {
            continue;
        }
        bool committed = false;
        if (!EG(exception)) {
            committed = php_type_byref_commit(arg);
        }
        if (!committed) {
            php_type_byref_restore_original(arg);
        }
        zend_hash_index_del(&TYPEG(byref_args), keys[i]);
    }
    efree(keys);
}
