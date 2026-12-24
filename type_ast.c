#include "type_internal.h"

/* Type AST allocation / destruction helpers. */

void php_type_node_free(php_type_node *node)
{
    if (!node) {
        return;
    }
    if (node->kind == PHP_TYPE_KIND_ARRAY) {
        php_type_node_free(node->child);
    } else if (node->kind == PHP_TYPE_KIND_UNION || node->kind == PHP_TYPE_KIND_INTERSECTION) {
        for (uint32_t i = 0; i < node->count; i++) {
            php_type_node_free(node->children[i]);
        }
        if (node->children) {
            efree(node->children);
        }
    }
    if (node->name) {
        zend_string_release(node->name);
    }
    efree(node);
}

void php_type_compiled_dtor(zval *zv)
{
    php_type_compiled *compiled = Z_PTR_P(zv);
    if (compiled) {
        php_type_node_free(compiled->node);
        if (compiled->expr) {
            zend_string_release(compiled->expr);
        }
        efree(compiled);
    }
}

void php_prop_rule_dtor(zval *zv)
{
    php_prop_rule *rule = Z_PTR_P(zv);
    if (rule) {
        efree(rule);
    }
}
