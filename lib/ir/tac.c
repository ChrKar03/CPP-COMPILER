#include "tac.h"
#include <string.h>
#include "utils.h"

// ========== Value Creation ========== //
Value* create_value(ValueKind kind, ValueType type, const char *name) {
    Value *v = malloc(sizeof(Value));
    v->kind = kind;
    v->type = type;
    v->name = name ? strdup(name) : NULL;
    v->use_list = NULL;
    memset(&v->data, 0, sizeof(v->data));
    return v;
}

Value* create_constant_int(int val) {
    Value *v = create_value(V_Constant, TYPE_I32, NULL);
    v->data.constant.val.i_val = val;
    return v;
}

Value* create_constant_float(float val) {
    Value *v = create_value(V_Constant, TYPE_F32, NULL);
    v->data.constant.val.f_val = val;
    return v;
}

Value* create_argument(int index, ValueType type, const char *name) {
    Value *v = create_value(V_Argument, type, name);
    v->data.argument.arg_index = index;
    return v;
}

// ========== Instruction Creation ========== //
Instruction* create_instruction(ir_op op, ValueType result_type, int num_ops, const char *name) {
    Instruction *inst = malloc(sizeof(Instruction));
    
    inst->base.base.kind = V_Instruction;
    inst->base.base.type = result_type;
    inst->base.base.name = name ? strdup(name) : NULL;
    inst->base.base.use_list = NULL;
    memset(&inst->base.base.data, 0, sizeof(inst->base.base.data));
    
    inst->base.num_operands = num_ops;
    inst->base.operands = num_ops > 0 ? xxx_calloc(num_ops, sizeof(Use)) : NULL;
    
    inst->opcode = op;
    inst->parent = NULL;
    inst->next = NULL;
    inst->prev = NULL;
    
    return inst;
}

void instruction_set_operand(Instruction *inst, int index, Value *operand) {
    if (index >= inst->base.num_operands) return;
    if (!operand) {
        fprintf(stderr, "Error: NULL operand passed to instruction_set_operand "
                "(inst=%s, index=%d)\n",
                inst->base.base.name ? inst->base.base.name : "?", index);
        return;
    }
    
    Use *u = &inst->base.operands[index];
    u->val = operand;
    u->user = &inst->base;
    u->next = operand->use_list;
    operand->use_list = u;
}

Value* instruction_get_operand(Instruction *inst, int index) {
    if (index >= inst->base.num_operands) return NULL;
    return inst->base.operands[index].val;
}

void instruction_replace_operand(Instruction *inst, int index, Value *new_operand) {
    if (index >= inst->base.num_operands) return;
    
    Use *u = &inst->base.operands[index];
    Value *old_operand = u->val;
    
    // Remove this Use from old operand's use list
    if (old_operand) {
        Use **tmp = &old_operand->use_list;
        while (*tmp) {
            if (*tmp == u) {
                *tmp = u->next;
                break;
            }
            tmp = &(*tmp)->next;
        }
    }
    
    // Set new operand
    u->val = new_operand;
    u->next = new_operand->use_list;
    new_operand->use_list = u;
}

void replace_all_uses_with(Value *old_val, Value *new_val) {
    if (old_val == new_val) return;
    
    Use *u = old_val->use_list;
    while (u) {
        Use *next = u->next;       
        u->val = new_val;
        u->next = new_val->use_list;
        new_val->use_list = u;
        u = next;
    }
    old_val->use_list = NULL;
}

void instruction_detach_operands(Instruction *inst) {
    for (int i = 0; i < inst->base.num_operands; i++) {
        Use *u = &inst->base.operands[i];
        Value *operand = u->val;
        if (!operand) continue;
        
        // Remove this Use from operand's use_list
        Use **pp = &operand->use_list;
        while (*pp) {
            if (*pp == u) {
                *pp = u->next;
                break;
            }
            pp = &(*pp)->next;
        }
        u->val = NULL;
        u->next = NULL;
    }
}

// ========== Classification Helpers ========== //

bool is_void_instruction(ir_op op) {
    switch (op) {
        case STORE:
        case JUMP:
        case BR:
        case RET:
        case RETV:
        case PARAM:
        case LABEL:
            return true;
        default:
            return false;
    }
}

bool is_terminator(ir_op op) {
    switch (op) {
        case JUMP:
        case BR:
        case RET:
        case RETV:
            return true;
        default:
            return false;
    }
}

// ========== String Helpers ========== //

const char* ir_op_to_string(ir_op op) {
    switch (op) {
        case ALLOCA:    return "alloca";
        case LOAD:      return "load";
        case STORE:     return "store";
        case ADD:       return "add";
        case SUB:       return "sub";
        case MUL:       return "mul";
        case DIV:       return "div";
        case MOD:       return "mod";
        case SHL:       return "shl";
        case SHR:       return "shr";
        case FADD:      return "fadd";
        case FSUB:      return "fsub";
        case FMUL:      return "fmul";
        case FDIV:      return "fdiv";
        case NEG:       return "neg";
        case FNEG:      return "fneg";
        case ITOF:      return "itof";
        case FTOI:      return "ftoi";
        case GET_PTR:   return "getptr";
        case LT:        return "lt";
        case LE:        return "le";
        case EQ:        return "eq";
        case NE:        return "ne";
        case GE:        return "ge";
        case GT:        return "gt";
        case FLT:       return "flt";
        case FLE:       return "fle";
        case FEQ:       return "feq";
        case FNE:       return "fne";
        case FGE:       return "fge";
        case FGT:       return "fgt";
        case AND:       return "and";
        case OR:        return "or";
        case NOT:       return "not";
        case LABEL:     return "label";
        case JUMP:      return "jump";
        case BR:        return "br";
        case PARAM:     return "param";
        case CALL:      return "call";
        case RET:       return "ret";
        case RETV:      return "ret";
        case PHI:       return "phi";
        default:        return "???";
    }
}

const char* value_type_to_string(ValueType type) {
    switch (type) {
        case TYPE_Void:     return "void";
        case TYPE_I32:      return "i32";
        case TYPE_I8:       return "i8";
        case TYPE_I1:       return "i1";
        case TYPE_F32:      return "f32";
        case TYPE_I32_Ptr:  return "i32*";
        case TYPE_Char_Ptr: return "i8*";
        default:            return "???";
    }
}

// ========== Print Functions ========== //

void print_value(Value *v) {
    if (!v) { printf("null"); return; }
    
    switch (v->kind) {
        case V_Constant:
            switch (v->type) {
                case TYPE_I32: case TYPE_I8: case TYPE_I1:
                    printf("%d", v->data.constant.val.i_val); break;
                case TYPE_F32:
                    printf("%f", v->data.constant.val.f_val); break;
                case TYPE_Char_Ptr:
                    if (v->data.constant.val.str_val)
                        printf("\"%s\"", v->data.constant.val.str_val);
                    else printf("null");
                    break;
                default:
                    printf("%d", v->data.constant.val.i_val);
            }
            break;
        case V_Instruction:
        case V_Argument:
            printf("%%%s", v->name ? v->name : "?");
            break;
        case V_Global:
        case V_Function:
            printf("@%s", v->name ? v->name : "?");
            break;
        case V_BasicBlock:
            printf("%s", v->name ? v->name : "?");
            break;
        default:
            printf("???");
    }
}

void print_instruction(Instruction *inst) {
    if (!inst) return;
    
    ir_op op = inst->opcode;
    const char *op_str = ir_op_to_string(op);
    
    // ========== Void-result instructions ========== //
    
    if (op == STORE) {
        Value *val = instruction_get_operand(inst, 0);
        Value *ptr = instruction_get_operand(inst, 1);
        printf("  store %s ", value_type_to_string(val ? val->type : TYPE_I32));
        print_value(val);
        printf(", ");
        print_value(ptr);
        printf("\n");
        return;
    }
    if (op == JUMP) {
        Value *target = instruction_get_operand(inst, 0);
        printf("  jump ");
        print_value(target);
        printf("\n");
        return;
    }
    if (op == BR) {
        Value *cond = instruction_get_operand(inst, 0);
        Value *true_bb = instruction_get_operand(inst, 1);
        Value *false_bb = instruction_get_operand(inst, 2);
        printf("  br ");
        print_value(cond);
        printf(", ");
        print_value(true_bb);
        printf(", ");
        print_value(false_bb);
        printf("\n");
        return;
    }
    if (op == RET) {
        printf("  ret void\n");
        return;
    }
    if (op == RETV) {
        Value *val = instruction_get_operand(inst, 0);
        printf("  ret %s ", value_type_to_string(val ? val->type : TYPE_I32));
        print_value(val);
        printf("\n");
        return;
    }
    if (op == PARAM) {
        Value *val = instruction_get_operand(inst, 0);
        printf("  param %s ", value_type_to_string(val ? val->type : TYPE_I32));
        print_value(val);
        printf("\n");
        return;
    }
    if (op == LABEL) {
        // Should not appear after CFG construction, but handle gracefully
        Value *bb_val = instruction_get_operand(inst, 0);
        printf("  ; label ");
        print_value(bb_val);
        printf("\n");
        return;
    }
    
    // ========== Instructions that produce a result ========== //
    
    const char *name = inst->base.base.name ? inst->base.base.name : "?";
    ValueType result_type = inst->base.base.type;
    
    if (op == ALLOCA) {
        printf("  %%%s = alloca %s\n", name, value_type_to_string(result_type));
        return;
    }
    if (op == CALL) {
        Value *func_val = instruction_get_operand(inst, 0);
        printf("  %%%s = call %s ", name, value_type_to_string(result_type));
        print_value(func_val);
        printf("\n");
        return;
    }
    if (op == LOAD) {
        Value *ptr = instruction_get_operand(inst, 0);
        printf("  %%%s = load %s, ", name, value_type_to_string(result_type));
        print_value(ptr);
        printf("\n");
        return;
    }
    // Unary (1 operand)
    if (inst->base.num_operands == 1) {
        Value *operand = instruction_get_operand(inst, 0);
        printf("  %%%s = %s %s ", name, op_str, value_type_to_string(result_type));
        print_value(operand);
        printf("\n");
        return;
    }
    
    // Binary (2 operands)
    if (inst->base.num_operands == 2) {
        Value *lhs = instruction_get_operand(inst, 0);
        Value *rhs = instruction_get_operand(inst, 1);
        printf("  %%%s = %s %s ", name, op_str, value_type_to_string(result_type));
        print_value(lhs);
        printf(", ");
        print_value(rhs);
        printf("\n");
        return;
    }
    
    // Fallback
    printf("  %%%s = %s %s ", name, op_str, value_type_to_string(result_type));
    for (int i = 0; i < inst->base.num_operands; i++) {
        print_value(instruction_get_operand(inst, i));
        if (i < inst->base.num_operands - 1) printf(", ");
    }
    printf("\n");
}

// ========== Destruction ========== //

void value_free(Value *v) {
    if (!v) return;
    free(v->name);
    if (v->kind == V_Constant && v->type == TYPE_Char_Ptr)
        free(v->data.constant.val.str_val);
    if (v->kind == V_Global && v->data.global.initializer)
        value_free(v->data.global.initializer);
    free(v);
}

void instruction_free(Instruction *inst) {
    if (!inst) return;
    free(inst->base.base.name);
    free(inst->base.operands);
    free(inst);
}