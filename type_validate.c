#include "type_internal.h"

/* Runtime type validation. */

/* -------------------------------------------------------------------------
 * Runtime type validation
 * ------------------------------------------------------------------------- */


static inline void php_validate_ctx_init(php_validate_ctx *ctx)
{
    memset(ctx, 0, sizeof(*ctx));
    ctx->path[0] = '\0';
}

static inline void php_validate_ctx_set_leaf(php_validate_ctx *ctx, const zval *value, uint32_t depth)
{
    if (!ctx->has_leaf || depth >= ctx->leaf_depth) {
        const char *name = Z_TYPE_P(value) == IS_REFERENCE
            ? "reference" : zend_zval_value_name(value);
        ctx->has_leaf = true;
        ctx->leaf_depth = depth;
        if (name) {
            snprintf(ctx->leaf_type, sizeof(ctx->leaf_type), "%s", name);
        } else {
            ctx->leaf_type[0] = '\0';
        }
    }
}

static inline void php_validate_ctx_set_leaf_name(php_validate_ctx *ctx, const char *name, uint32_t depth)
{
    if (!ctx->has_leaf || depth >= ctx->leaf_depth) {
        ctx->has_leaf = true;
        ctx->leaf_depth = depth;
        snprintf(ctx->leaf_type, sizeof(ctx->leaf_type), "%s", name);
    }
}

static inline void php_validate_path_append_key(php_validate_ctx *ctx, zend_ulong index, zend_string *key)
{
    char part[96];
    int len;

    if (key) {
        int key_len = (int)MIN(ZSTR_LEN(key), 40);
        len = snprintf(part, sizeof(part), "[\"%.*s%s\"]",
            key_len, ZSTR_VAL(key), ZSTR_LEN(key) > 40 ? "..." : "");
    } else {
        len = snprintf(part, sizeof(part), "[%ld]", (long)index);
    }

    if (len < 0) {
        return;
    }
    if ((size_t)len >= sizeof(part)) {
        len = (int)sizeof(part) - 1;
    }

    if (ctx->path_len + (uint32_t)len < sizeof(ctx->path)) {
        memcpy(ctx->path + ctx->path_len, part, (size_t)len);
        ctx->path_len += (uint32_t)len;
        ctx->path[ctx->path_len] = '\0';
    }
}

static zend_class_entry *php_type_resolve_class(zend_string *lcname, zend_class_entry *scope)
{
    const char *name = ZSTR_VAL(lcname);
    size_t len = ZSTR_LEN(lcname);

    if (len > 0 && name[0] == '\\') {
        name++;
        len--;
    }

    if (len > 0 && !scope) {
        /* fall through to global lookup below */
    }

    if (scope && scope->name && len > 0) {
        const char *scope_name = ZSTR_VAL(scope->name);
        size_t scope_len = ZSTR_LEN(scope->name);
        const char *last_sep = NULL;

        for (size_t i = 0; i < scope_len; i++) {
            if (scope_name[i] == '\\') {
                last_sep = scope_name + i;
            }
        }

        if (last_sep && !(ZSTR_LEN(lcname) > 0 && ZSTR_VAL(lcname)[0] == '\\')) {
            size_t ns_len = (size_t)(last_sep - scope_name);
            size_t candidate_len = ns_len + 1 + len;
            char *candidate_buf = emalloc(candidate_len + 1);
            memcpy(candidate_buf, scope_name, ns_len);
            candidate_buf[ns_len] = '\\';
            memcpy(candidate_buf + ns_len + 1, name, len);
            candidate_buf[candidate_len] = '\0';

            zend_string *candidate = zend_string_init(candidate_buf, candidate_len, 0);
            efree(candidate_buf);

            zend_class_entry *ce = zend_lookup_class(candidate);
            zend_string_release(candidate);
            if (ce) {
                return ce;
            }
            if (EG(exception)) {
                return NULL;
            }
        }
    }

    zend_string *lookup = zend_string_init(name, len, 0);
    zend_class_entry *ce = zend_lookup_class(lookup);
    zend_string_release(lookup);
    return ce;
}

static bool php_type_matches_array_key_int(const zval *value)
{
    if (Z_TYPE_P(value) != IS_ARRAY) {
        return false;
    }

    HashTable *ht = Z_ARRVAL_P(value);
    if (zend_array_is_list(ht)) {
        return false;
    }

    zend_ulong index;
    zend_string *key;
    ZEND_HASH_FOREACH_KEY(ht, index, key) {
        (void)index;
        if (key != NULL) {
            return false;
        }
    } ZEND_HASH_FOREACH_END();
    return true;
}

static bool php_type_matches_array_key_string(const zval *value)
{
    if (Z_TYPE_P(value) != IS_ARRAY) {
        return false;
    }

    zend_ulong index;
    zend_string *key;
    ZEND_HASH_FOREACH_KEY(Z_ARRVAL_P(value), index, key) {
        (void)index;
        if (key == NULL) {
            return false;
        }
    } ZEND_HASH_FOREACH_END();
    return true;
}

static bool php_type_matches_non_empty_array(const zval *value)
{
    return Z_TYPE_P(value) == IS_ARRAY &&
        zend_hash_num_elements(Z_ARRVAL_P(value)) > 0;
}

static bool php_type_is_class_string(zend_string *name)
{
    const char *val = ZSTR_VAL(name);
    size_t len = ZSTR_LEN(name);

    if (len > 0 && val[0] == '\\') {
        val++;
        len--;
    }
    if (len == 0) {
        return false;
    }

    zend_string *lookup = zend_string_init(val, len, 0);
    zend_class_entry *ce = zend_lookup_class(lookup);
    zend_string_release(lookup);
    return ce != NULL;
}

static bool php_type_match_node(
    const php_type_node *node,
    const zval *value,
    zend_class_entry *scope,
    php_validate_ctx *ctx,
    uint32_t depth)
{
    if (Z_TYPE_P(value) == IS_REFERENCE) {
        php_validate_ctx_set_leaf(ctx, value, depth);
        return false;
    }

    switch (node->kind) {
        case PHP_TYPE_KIND_ARRAY: {
            if (Z_TYPE_P(value) != IS_ARRAY) {
                php_validate_ctx_set_leaf(ctx, value, depth);
                return false;
            }

            uint32_t saved_path_len = ctx->path_len;
            HashTable *ht = Z_ARRVAL_P(value);

            if (!zend_array_is_list(ht)) {
                zend_ulong expected_index = 0;
                zend_ulong bad_index = 0;
                zend_string *bad_key = NULL;
                zend_string *key;
                zend_ulong index;

                ZEND_HASH_FOREACH_KEY(ht, index, key) {
                    if (key != NULL || index != expected_index) {
                        bad_index = index;
                        bad_key = key;
                        break;
                    }
                    expected_index++;
                } ZEND_HASH_FOREACH_END();

                php_validate_path_append_key(ctx, bad_index, bad_key);
                php_validate_ctx_set_leaf_name(ctx, "non-list array", depth);
                return false;
            }

            zend_ulong index;
            zend_string *key;
            zval *elem;

            ZEND_HASH_FOREACH_KEY_VAL(ht, index, key, elem) {
                ctx->path_len = saved_path_len;
                ctx->path[ctx->path_len] = '\0';
                php_validate_path_append_key(ctx, index, key);

                if (!php_type_match_node(node->child, elem, scope, ctx, depth + 1)) {
                    return false;
                }
            } ZEND_HASH_FOREACH_END();

            ctx->path_len = saved_path_len;
            ctx->path[ctx->path_len] = '\0';
            return true;
        }

        case PHP_TYPE_KIND_UNION: {
            php_validate_ctx best = *ctx;
            bool have_best = false;

            for (uint32_t i = 0; i < node->count; i++) {
                php_validate_ctx trial = *ctx;
                if (php_type_match_node(node->children[i], value, scope,
                        &trial, depth)) {
                    return true;
                }
                if (EG(exception)) {
                    return false;
                }
                if (!have_best || trial.leaf_depth > best.leaf_depth) {
                    best = trial;
                    have_best = true;
                }
            }

            if (have_best) {
                *ctx = best;
            }
            return false;
        }

        case PHP_TYPE_KIND_INTERSECTION: {
            for (uint32_t i = 0; i < node->count; i++) {
                if (!php_type_match_node(node->children[i], value, scope,
                        ctx, depth)) {
                    return false;
                }
            }
            return true;
        }

        case PHP_TYPE_KIND_NAMED:
        default:
            break;
    }

    switch (node->builtin) {
        case PHP_TYPE_BUILTIN_MIXED:
            return true;

        case PHP_TYPE_BUILTIN_INT:
            if (Z_TYPE_P(value) == IS_LONG) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_FLOAT:
            if (Z_TYPE_P(value) == IS_DOUBLE || Z_TYPE_P(value) == IS_LONG) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_STRING:
            if (Z_TYPE_P(value) == IS_STRING) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_BOOL:
            if (Z_TYPE_P(value) == IS_TRUE || Z_TYPE_P(value) == IS_FALSE) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_TRUE:
            return Z_TYPE_P(value) == IS_TRUE;

        case PHP_TYPE_BUILTIN_FALSE:
            return Z_TYPE_P(value) == IS_FALSE;

        case PHP_TYPE_BUILTIN_NULL:
        case PHP_TYPE_BUILTIN_VOID:
            if (Z_TYPE_P(value) == IS_NULL) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NEVER:
            break;

        case PHP_TYPE_BUILTIN_ARRAY:
            if (Z_TYPE_P(value) == IS_ARRAY) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_OBJECT:
            if (Z_TYPE_P(value) == IS_OBJECT) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_CALLABLE:
            if (zend_is_callable(value, 0, NULL)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_ITERABLE:
            if (Z_TYPE_P(value) == IS_ARRAY ||
                (Z_TYPE_P(value) == IS_OBJECT &&
                 instanceof_function(Z_OBJCE_P(value), zend_ce_traversable))) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_RESOURCE:
            if (Z_TYPE_P(value) == IS_RESOURCE) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_SCALAR:
            if (Z_TYPE_P(value) == IS_LONG || Z_TYPE_P(value) == IS_DOUBLE ||
                Z_TYPE_P(value) == IS_STRING ||
                Z_TYPE_P(value) == IS_TRUE || Z_TYPE_P(value) == IS_FALSE) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NUMERIC:
            if (Z_TYPE_P(value) == IS_LONG || Z_TYPE_P(value) == IS_DOUBLE) {
                return true;
            }
            if (Z_TYPE_P(value) == IS_STRING) {
                zend_long lval;
                double dval;
                if (is_numeric_string(Z_STRVAL_P(value), Z_STRLEN_P(value),
                                      &lval, &dval, 0) != 0) {
                    return true;
                }
            }
            break;

        case PHP_TYPE_BUILTIN_POSITIVE_INT:
            if (Z_TYPE_P(value) == IS_LONG && Z_LVAL_P(value) > 0) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NEGATIVE_INT:
            if (Z_TYPE_P(value) == IS_LONG && Z_LVAL_P(value) < 0) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_POSITIVE_FLOAT:
            if ((Z_TYPE_P(value) == IS_DOUBLE && Z_DVAL_P(value) > 0) ||
                (Z_TYPE_P(value) == IS_LONG && Z_LVAL_P(value) > 0)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NEGATIVE_FLOAT:
            if ((Z_TYPE_P(value) == IS_DOUBLE && Z_DVAL_P(value) < 0) ||
                (Z_TYPE_P(value) == IS_LONG && Z_LVAL_P(value) < 0)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_FINITE_FLOAT:
            if ((Z_TYPE_P(value) == IS_DOUBLE && zend_finite(Z_DVAL_P(value))) ||
                Z_TYPE_P(value) == IS_LONG) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_ARRAY_KEY_INT:
            if (php_type_matches_array_key_int(value)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_ARRAY_KEY_STRING:
            if (php_type_matches_array_key_string(value)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NON_EMPTY_ARRAY:
            if (php_type_matches_non_empty_array(value)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_NON_EMPTY_STRING:
            if (Z_TYPE_P(value) == IS_STRING && Z_STRLEN_P(value) > 0) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_CLASS_STRING:
            if (Z_TYPE_P(value) == IS_STRING &&
                php_type_is_class_string(Z_STR_P(value))) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_SELF:
        case PHP_TYPE_BUILTIN_STATIC:
            if (scope && Z_TYPE_P(value) == IS_OBJECT &&
                instanceof_function(Z_OBJCE_P(value), scope)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_PARENT:
            if (scope && scope->parent && Z_TYPE_P(value) == IS_OBJECT &&
                instanceof_function(Z_OBJCE_P(value), scope->parent)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_LITERAL:
            if (Z_TYPE_P(value) == IS_STRING &&
                zend_string_equals(Z_STR_P(value), node->name)) {
                return true;
            }
            break;

        case PHP_TYPE_BUILTIN_CLASS:
            if (Z_TYPE_P(value) == IS_OBJECT) {
                zend_class_entry *ce = php_type_resolve_class(node->name, scope);
                if (ce && instanceof_function(Z_OBJCE_P(value), ce)) {
                    return true;
                }
            }
            break;
    }

    php_validate_ctx_set_leaf(ctx, value, depth);
    return false;
}

bool php_type_validate_zval(
    php_type_compiled *compiled,
    const zval *value,
    zend_class_entry *scope,
    php_validate_ctx *ctx)
{
    php_validate_ctx_init(ctx);

    if (Z_TYPE_P(value) == IS_REFERENCE) {
        php_validate_ctx_set_leaf(ctx, value, 0);
        return false;
    }

    return php_type_match_node(compiled->node, value, scope, ctx, 0);
}
