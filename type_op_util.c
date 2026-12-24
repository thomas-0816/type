#include "type_internal.h"

/* Shared property validation helper. */

bool php_type_validate_property_assignment(
    zend_execute_data *execute_data,
    const zend_op *opline,
    zval *value)
{
    if (!value) {
        return true;
    }

    zend_object *object = php_type_object_from_op(opline, execute_data);
    if (!object) {
        return true;
    }

    zend_string *name = php_type_property_name_from_op(opline, execute_data);
    if (!name) {
        return true;
    }

    zend_property_info *prop_info = php_type_find_property_for_object(object, name);
    if (!prop_info) {
        return true;
    }

    php_prop_rule *rule = php_get_property_rule(prop_info);
    if (!rule) {
        return !EG(exception);
    }

    while (Z_ISREF_P(value)) {
        value = Z_REFVAL_P(value);
    }

    php_validate_ctx ctx;
    if (php_type_validate_zval(rule->compiled, value, prop_info->ce, &ctx)) {
        return true;
    }

    if (!EG(exception)) {
        php_throw_property_type_error(prop_info, rule->compiled, value, &ctx);
    }
    return false;
}
