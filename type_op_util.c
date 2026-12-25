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

/* -------------------------------------------------------------------------
 * Skipped VM handler operand cleanup
 * ------------------------------------------------------------------------- */

static void php_type_free_operand(
    uint8_t op_type,
    znode_op node,
    zend_execute_data *execute_data)
{
    if (op_type & (IS_TMP_VAR | IS_VAR)) {
        zval_ptr_dtor_nogc(EX_VAR(node.var));
    }
}

/* Intercepted opcodes' original handlers consume or free their temporary
 * operands; assignment opcodes also have a following OP_DATA operand. */
void php_type_free_skipped_operands(
    const zend_op *opline,
    zend_execute_data *execute_data)
{
    if (!opline) {
        return;
    }

    php_type_free_operand(opline->op1_type, opline->op1, execute_data);
    php_type_free_operand(opline->op2_type, opline->op2, execute_data);

    switch (opline->opcode) {
        case ZEND_ASSIGN_OBJ:
        case ZEND_ASSIGN_OBJ_OP:
        case ZEND_ASSIGN_DIM:
        case ZEND_ASSIGN_DIM_OP:
        case ZEND_ASSIGN_OBJ_REF:
            if ((opline + 1)->opcode == ZEND_OP_DATA) {
                php_type_free_operand(
                    (opline + 1)->op1_type, (opline + 1)->op1, execute_data);
            }
            break;

        default:
            break;
    }
}
