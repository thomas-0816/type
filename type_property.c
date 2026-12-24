#include "type_internal.h"

/* Property type rules and diagnostics. */

/* -------------------------------------------------------------------------
 * Property rules
 * ------------------------------------------------------------------------- */

static const char *php_property_name(const zend_property_info *prop_info, char *buf, size_t buf_size)
{
    const char *name = ZSTR_VAL(prop_info->name);
    size_t len = ZSTR_LEN(prop_info->name);

    if (len > 0 && name[0] == '\0') {
        const char *class_name = NULL;
        const char *prop_name = NULL;
        size_t prop_len = 0;
        if (zend_unmangle_property_name_ex(prop_info->name, &class_name, &prop_name, &prop_len) == SUCCESS) {
            name = prop_name;
            len = prop_len;
        }
    }
    snprintf(buf, buf_size, "%.*s", (int)len, name);
    return buf;
}

php_prop_rule *php_get_property_rule(zend_property_info *prop_info)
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
    TYPEG(prop_cache_misses)++;

    zend_attribute *attr = zend_get_attribute_str(prop_info->attributes, "type", sizeof("type") - 1);
    if (!attr) {
        return NULL;
    }

    char prop_name[128];
    php_property_name(prop_info, prop_name, sizeof(prop_name));

    if (attr->argc < 1) {
        zend_throw_error(NULL, "Type attribute on property %s::$%s requires a type expression",
            ZSTR_VAL(prop_info->ce->name), prop_name);
        return NULL;
    }

    zval val;
    if (zend_get_attribute_value(&val, attr, 0, prop_info->ce) != SUCCESS) {
        if (!EG(exception)) {
            zend_throw_error(NULL, "Could not evaluate Type attribute on property %s::$%s",
                ZSTR_VAL(prop_info->ce->name), prop_name);
        }
        return NULL;
    }

    if (Z_TYPE(val) != IS_STRING) {
        zval_ptr_dtor(&val);
        zend_throw_error(NULL, "Type attribute on property %s::$%s expects a string type expression",
            ZSTR_VAL(prop_info->ce->name), prop_name);
        return NULL;
    }

    php_type_compiled *compiled = php_type_get_compiled(Z_STR(val));
    zval_ptr_dtor(&val);
    if (!compiled) {
        return NULL;
    }

    rule = emalloc(sizeof(php_prop_rule));
    rule->compiled = compiled;
    zend_hash_index_add_ptr(&TYPEG(prop_cache), key, rule);
    return rule;
}

void php_throw_property_type_error(
    zend_property_info *prop_info,
    php_type_compiled *compiled,
    const zval *value,
    php_validate_ctx *ctx)
{
    const char *leaf_name = ctx->has_leaf ? ctx->leaf_type : zend_zval_value_name(value);
    char prop_name[128];
    php_property_name(prop_info, prop_name, sizeof(prop_name));

    if (ctx->has_leaf && ctx->path_len > 0) {
        zend_type_error(
            "Cannot assign %s to property %s::$%s of type %s (at %s)",
            leaf_name,
            ZSTR_VAL(prop_info->ce->name),
            prop_name,
            ZSTR_VAL(compiled->expr),
            ctx->path);
    } else {
        zend_type_error(
            "Cannot assign %s to property %s::$%s of type %s",
            leaf_name,
            ZSTR_VAL(prop_info->ce->name),
            prop_name,
            ZSTR_VAL(compiled->expr));
    }
}

void php_throw_property_reference_error(
    zend_property_info *prop_info,
    php_type_compiled *compiled)
{
    char prop_name[128];
    php_property_name(prop_info, prop_name, sizeof(prop_name));
    zend_type_error(
        "Cannot create a reference to property %s::$%s of type %s",
        ZSTR_VAL(prop_info->ce->name),
        prop_name,
        ZSTR_VAL(compiled->expr));
}

void php_throw_property_reference_error_at(
    zend_property_info *prop_info,
    php_type_compiled *compiled,
    php_temp_prop *temp)
{
    char prop_name[128];
    char path[256];
    php_property_name(prop_info, prop_name, sizeof(prop_name));

    path[0] = '\0';
    size_t path_len = 0;
    if (temp) {
        for (uint32_t i = 0; i < temp->path_count; i++) {
            if (temp->path[i].is_append) {
                continue;
            }
            char part[96];
            int len;
            if (temp->path[i].is_string) {
                int key_len = (int)MIN(ZSTR_LEN(temp->path[i].key), 40);
                len = snprintf(part, sizeof(part), "[\"%.*s%s\"]",
                    key_len, ZSTR_VAL(temp->path[i].key),
                    ZSTR_LEN(temp->path[i].key) > 40 ? "..." : "");
            } else {
                len = snprintf(part, sizeof(part), "[%ld]", (long)temp->path[i].index);
            }
            if (len > 0 && path_len + (size_t)len < sizeof(path)) {
                memcpy(path + path_len, part, (size_t)len);
                path_len += (size_t)len;
                path[path_len] = '\0';
            }
        }
    }

    if (path_len > 0) {
        zend_type_error(
            "Cannot create a reference to property %s::$%s of type %s (at %s)",
            ZSTR_VAL(prop_info->ce->name), prop_name,
            ZSTR_VAL(compiled->expr), path);
    } else {
        php_throw_property_reference_error(prop_info, compiled);
    }
}
