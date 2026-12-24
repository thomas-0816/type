#include "type_internal.h"

/* Shared opcode operand and property lookup helpers. */

zval *php_type_op_zval(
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

zend_object *php_type_object_from_op(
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

zend_string *php_type_property_name_from_op(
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

zend_property_info *php_type_find_property_for_object(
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


zval *php_type_op_slot(
    const zend_op *opline,
    uint8_t op_type,
    znode_op node,
    zend_execute_data *execute_data)
{
    switch (op_type) {
        case IS_CV:
        case IS_VAR:
        case IS_TMP_VAR:
            return EX_VAR(node.var);
        default:
            (void)opline;
            (void)execute_data;
            return NULL;
    }
}
