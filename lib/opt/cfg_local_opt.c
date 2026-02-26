#include "cfg_local_opt.h"
#include <string.h>
#include <stddef.h>
#include <limits.h>

// ========== Static Helpers ========== //

static bool is_const_int(Value *v) {
    return v && v->kind == V_Constant &&
           (v->type == TYPE_I32 || v->type == TYPE_I8 || v->type == TYPE_I1);
}

static bool is_const_float(Value *v) {
    return v && v->kind == V_Constant && v->type == TYPE_F32;
}

static int get_int(Value *v) {
    return v->data.constant.val.i_val;
}

static float get_float(Value *v) {
    return v->data.constant.val.f_val;
}

static bool has_uses(Value *v) {
    return v && v->use_list != NULL;
}

// True for instructions that must not be removed by DCE
static bool has_side_effects(ir_op op) {
    switch (op) {
        case STORE: case CALL: case RET: case RETV:
        case JUMP:  case BR:   case PARAM: case LABEL:
            return true;
        default:
            return false;
    }
}

// True for ops where operand order doesn't matter (a OP b == b OP a).
static bool is_commutative(ir_op op) {
    switch (op) {
        case ADD: case MUL: case FADD: case FMUL:
        case EQ:  case NE:  case FEQ:  case FNE:
        case AND: case OR:
            return true;
        default:
            return false;
    }
}

static void erase_instruction(BasicBlock *bb, Instruction *inst) {
    // Detach this instruction's Uses from its operands' use_lists
    for (int i = 0; i < inst->base.num_operands; i++) {
        Use *u = &inst->base.operands[i];
        Value *operand = u->val;
        if (!operand) continue;
        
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
    
    bb_remove_instruction(bb, inst);
}

static inline Instruction* value_to_instruction(Value *v) {
    if (!v || v->kind != V_Instruction) return NULL;
    return (Instruction *)v;
}

static int log2_if_power_of_2(int v) {
    if (v <= 0) return -1;
    if (v & (v - 1)) return -1;  // e.g 100 & 011
    int n = 0;
    while (v > 1) { v >>= 1; n++; }
    return n;
}

// ========== Pass 1: Constant Folding ========== //
bool opt_constant_fold(BasicBlock *bb) {
    bool changed = false;
    Instruction *inst = bb->head;
    
    while (inst) {
        Instruction *next = inst->next; 
        Value *folded_val = NULL;
        int num_ops = inst->base.num_operands;

        // ========== Binary Operations (2 Operands) ========== //
        if (num_ops == 2) {
            Value *lhs = instruction_get_operand(inst, 0);
            Value *rhs = instruction_get_operand(inst, 1);

            if (is_const_int(lhs) && is_const_int(rhs)) {
               
                unsigned int a = (unsigned int)get_int(lhs);
                unsigned int b = (unsigned int)get_int(rhs);
                unsigned int res;
                bool valid = true;

                switch (inst->opcode) {
                    case ADD: res = a + b; break;
                    case SUB: res = a - b; break;
                    case MUL: res = a * b; break;
                    case DIV: if (b == 0) valid = false; else res = (int)a / (int)b; break;
                    case MOD: if (b == 0) valid = false; else res = (int)a % (int)b; break;
                    case SHL: if (b >= 32) valid = false; else res = a << b; break;
                    case SHR: if (b >= 32) valid = false; else res = a >> b; break;
                    case AND: res = a & b; break;
                    case OR:  res = a | b; break;
                   
                    case LT:  res = (int)a <  (int)b; break;
                    case LE:  res = (int)a <= (int)b; break;
                    case EQ:  res = (int)a == (int)b; break;
                    case NE:  res = (int)a != (int)b; break;
                    case GE:  res = (int)a >= (int)b; break;
                    case GT:  res = (int)a >  (int)b; break;
                    default:  valid = false;
                }
                if (valid) folded_val = create_constant_int((int)res);
            } 
            else if (is_const_float(lhs) && is_const_float(rhs)) {
                float a = get_float(lhs), b = get_float(rhs);
                
                switch (inst->opcode) {
                    case FADD: folded_val = create_constant_float(a + b); break;
                    case FSUB: folded_val = create_constant_float(a - b); break;
                    case FMUL: folded_val = create_constant_float(a * b); break;
                    case FDIV: if (b != 0.0f) folded_val = create_constant_float(a / b); break;
                    
                    case FLT:  folded_val = create_constant_int(a <  b); break;
                    case FLE:  folded_val = create_constant_int(a <= b); break;
                    case FEQ:  folded_val = create_constant_int(a == b); break;
                    case FNE:  folded_val = create_constant_int(a != b); break;
                    default:   break;
                }
            }
        }
        // ========== Unary Operations (1 Operand) ========== //
        else if (num_ops == 1) {
            Value *op = instruction_get_operand(inst, 0);

            if (is_const_int(op)) {
                int a = get_int(op);
                switch (inst->opcode) {
                    case NEG: folded_val = create_constant_int(-a); break;
                    case NOT: folded_val = create_constant_int(~a); break;
                    default:  break;
                }
            } else if (is_const_float(op) && inst->opcode == FNEG) {
                folded_val = create_constant_float(-get_float(op));
            }
        }

        // ========== Apply Folding ========== //
        if (folded_val) {
            replace_all_uses_with(&inst->base.base, folded_val);
            erase_instruction(bb, inst);
            changed = true;
        }

        inst = next;
    }
    return changed;
}

// ========== Pass 2: Algebraic Identities ========== //
static Value* simplify_binary(Instruction *inst) {
    Value *lhs = instruction_get_operand(inst, 0);
    Value *rhs = instruction_get_operand(inst, 1);
    
    if (!lhs || !rhs) return NULL;
    
    bool lhs_is_const_int = is_const_int(lhs);
    bool rhs_is_const_int = is_const_int(rhs);
    int lhs_int_val = lhs_is_const_int ? get_int(lhs) : 0;
    int rhs_int_val = rhs_is_const_int ? get_int(rhs) : 0;
    
    bool lhs_is_const_float = is_const_float(lhs);
    bool rhs_is_const_float = is_const_float(rhs);
    float lhs_float_val = lhs_is_const_float ? get_float(lhs) : 0.0f;
    float rhs_float_val = rhs_is_const_float ? get_float(rhs) : 0.0f;
    
    switch (inst->opcode) {
        // ========== Integer arithmetic ========== //
        case ADD:
            if (rhs_is_const_int && rhs_int_val == 0) return lhs;  
            if (lhs_is_const_int && lhs_int_val == 0) return rhs; 
            break;
            
        case SUB:
            if (rhs_is_const_int && rhs_int_val == 0) return lhs;             
            if (lhs == rhs) return create_constant_int(0);                    
            break;
            
        case MUL:
            if (lhs_is_const_int && lhs_int_val == 0) return lhs; 
            if (rhs_is_const_int && rhs_int_val == 0) return rhs; 
            if (lhs_is_const_int && lhs_int_val == 1) return rhs;  
            if (rhs_is_const_int && rhs_int_val == 1) return lhs;  
            break;
            
        case DIV:
            if (rhs_is_const_int && rhs_int_val == 1) return lhs;  

            if (lhs == rhs && lhs->kind != V_Constant)
                return create_constant_int(1);
            break;
            
        case MOD:
            if (rhs_is_const_int && rhs_int_val == 1) return create_constant_int(0);    
            break;
            
        case SHL:
            if (rhs_is_const_int && rhs_int_val == 0) return lhs;             
            if (lhs_is_const_int && lhs_int_val == 0) return create_constant_int(0);  
            break;
            
        case SHR:
            if (rhs_is_const_int && rhs_int_val == 0) return lhs;              
            if (lhs_is_const_int && lhs_int_val == 0) return create_constant_int(0);  
            break;
            
        // ========== Float arithmetic ========== //
        case FADD:
            if (rhs_is_const_float && rhs_float_val == 0.0f) return lhs; 
            if (lhs_is_const_float && lhs_float_val == 0.0f) return rhs;  
            break;
            
        case FSUB:
            if (rhs_is_const_float && rhs_float_val == 0.0f) return lhs;  
            break;
            
        case FMUL:
            if (lhs_is_const_float && lhs_float_val == 0.0f) return lhs;
            if (rhs_is_const_float && rhs_float_val == 0.0f) return rhs; 
            if (lhs_is_const_float && lhs_float_val == 1.0f) return rhs;  
            if (rhs_is_const_float && rhs_float_val == 1.0f) return lhs;  
            break;
            
        case FDIV:
            if (rhs_is_const_float && rhs_float_val == 1.0f) return lhs; 
            break;
            
        // ========== Logical operations ========== //
        case AND:
            if (lhs_is_const_int && lhs_int_val == 0) return lhs; 
            if (rhs_is_const_int && rhs_int_val == 0) return rhs;  
            break;
            
        case OR:
            if (lhs_is_const_int && lhs_int_val == 0) return rhs;  
            if (rhs_is_const_int && rhs_int_val == 0) return lhs;  
            if (lhs_is_const_int && lhs_int_val != 0) return create_constant_int(1);  
            if (rhs_is_const_int && rhs_int_val != 0) return create_constant_int(1);  
            break;
            
        // ========== Comparisons with same operands ========== //
        case EQ: case FEQ:
        case LE: case GE:
        case FLE: case FGE:
            if (lhs == rhs) return create_constant_int(1);  
            break;
            
        case NE: case FNE:
        case LT: case GT:
        case FLT: case FGT:
            if (lhs == rhs) return create_constant_int(0);  
            break;
            
        default:
            break;
    }
    
    return NULL;
}

static Value* simplify_unary(Instruction *inst) {
    Value *operand = instruction_get_operand(inst, 0);
    Instruction *inner = value_to_instruction(operand);
    
    if (!inner) return NULL;
    
    if (inst->opcode == inner->opcode) {
        if (inst->opcode == NEG || inst->opcode == NOT || inst->opcode == FNEG) {
            return instruction_get_operand(inner, 0);
        }
    }
    
    return NULL;
}

// ========== Pass 2: Algebraic Identities ========== //
bool opt_algebraic_identities(BasicBlock *bb) {
    bool changed = false;
    Instruction *inst = bb->head;
    
    while (inst) {
        Instruction *next = inst->next;
        Value *replacement = NULL;
        
        if (inst->base.num_operands == 2) {
            replacement = simplify_binary(inst);
        } else if (inst->base.num_operands == 1) {
            replacement = simplify_unary(inst);
        }
        
        if (replacement) {
            replace_all_uses_with((Value *)inst, replacement);
            erase_instruction(bb, inst);
            changed = true;
        }
        
        inst = next;
    }
    
    return changed;
}

// ========== Pass 3: Strength Reduction ========== //
bool opt_strength_reduction(BasicBlock *bb) {
    bool changed = false;
    Instruction *inst = bb->head;
    
    while (inst) {
        Instruction *next = inst->next;
        
        if (inst->opcode == MUL && inst->base.num_operands == 2) {
            Value *lhs = instruction_get_operand(inst, 0);
            Value *rhs = instruction_get_operand(inst, 1);
            
            Value *var = lhs;
            Value *con = rhs;
            if (is_const_int(lhs) && !is_const_int(rhs)) {
                var = rhs;
                con = lhs;
            }
            
            if (is_const_int(con)) {
                int cv = get_int(con);
                
                // MUL(x, -1) -> NEG(x)
                if (cv == -1) {
                    inst->opcode = NEG;
                    instruction_replace_operand(inst, 0, var);
                    
                    // Detach second operand from use chain
                    Value *val_to_detach = instruction_get_operand(inst, 1);
                    if (val_to_detach) {
                        Use *u_node = &inst->base.operands[1];
                        Use **pp = &val_to_detach->use_list;
                        while (*pp) {
                            if (*pp == u_node) {
                                *pp = u_node->next;
                                break;
                            }
                            pp = &(*pp)->next;
                        }
                        u_node->val = NULL;
                        u_node->next = NULL;
                    }
                    inst->base.num_operands = 1;
                    changed = true;
                }
                // MUL(x, 2^n) -> SHL(x, n)
                else {
                    int n = log2_if_power_of_2(cv);
                    if (n >= 1) {
                        inst->opcode = SHL;
                        Value *shift_amt = create_constant_int(n);
                        instruction_replace_operand(inst, 0, var);
                        instruction_replace_operand(inst, 1, shift_amt);
                        changed = true;
                    }
                }
            }
        }
        
        inst = next;
    }
    
    return changed;
}

// ========== Pass 4: Local DCE ========== //
bool opt_local_dce(BasicBlock *bb) {
    bool changed = false;
    Instruction *inst = bb->tail;
    
    while (inst) {
        Instruction *prev = inst->prev;
        
        if (!has_side_effects(inst->opcode) &&
            !is_void_instruction(inst->opcode) &&
            !has_uses(&inst->base.base))
        {
            erase_instruction(bb, inst);
            changed = true;
        }
        
        inst = prev;
    }
    
    return changed;
}

// ========== Pass 5: Dead Store Elimination ========== //

#define DSE_MAX_PENDING 256

typedef struct {
    Value       *addr;          
    Instruction *store_inst;   
} PendingStore;

bool opt_dead_store_elim(BasicBlock *bb) {
    bool changed = false;
    
    PendingStore pending[DSE_MAX_PENDING];
    int num_pending = 0;
    
    Instruction *inst = bb->head;
    while (inst) {
        Instruction *next = inst->next;
        
        if (inst->opcode == STORE) {
            Value *addr = instruction_get_operand(inst, 1);
            bool found = false;
            
            // If there is a pending store to this address remove it
            for (int i = 0; i < num_pending; i++) {
                if (pending[i].addr == addr) {
                    erase_instruction(bb, pending[i].store_inst);
                    pending[i].store_inst = inst;
                    changed = true;
                    found = true;
                    break;
                }
            }
            
            // Add to pending stores 
            if (!found && num_pending < DSE_MAX_PENDING) {
                pending[num_pending].addr = addr;
                pending[num_pending].store_inst = inst;
                num_pending++;
            }
        }
        // Clear pending store to this address
        else if (inst->opcode == LOAD) {
            Value *addr = instruction_get_operand(inst, 0);
            for (int i = 0; i < num_pending; i++) {
                if (pending[i].addr == addr) {
                    pending[i] = pending[--num_pending]; // swap with last
                    break;
                }
            }
        }
        
        else if (inst->opcode == CALL) {
            // call may read any memory 
            num_pending = 0;
        }
        
        inst = next;
    }
    
    return changed;
}

// ========== Pass 6: Local Value Numbering ========== //

#define LVN_MAX 512

// Maps a Value* to its value number.
typedef struct {
    Value *val;
    int    vn;
} VNMapEntry;

// Maps (opcode, vn_left, vn_right)
typedef struct {
    ir_op   op;
    int     vn_left;
    int     vn_right;   // -1 for unops
    Value  *leader;     // result of the first matching instruction
} LVNExprEntry;

typedef struct {
    VNMapEntry   vmap[LVN_MAX];
    int          vmap_count;
    LVNExprEntry exprs[LVN_MAX];
    int          expr_count;
    int          next_vn;
} LVNTable;

static void lvn_init(LVNTable *t) {
    t->vmap_count = 0;
    t->expr_count = 0;
    t->next_vn = 0;
}

// Get or assign a value number for a Value.
static int lvn_get_vn(LVNTable *t, Value *v) {

    for (int i = 0; i < t->vmap_count; i++) {
        if (t->vmap[i].val == v)
            return t->vmap[i].vn;
    }

    int vn = t->next_vn++;
    if (t->vmap_count < LVN_MAX) {
        t->vmap[t->vmap_count].val = v;
        t->vmap[t->vmap_count].vn  = vn;
        t->vmap_count++;
    }
    return vn;
}

// Look up an expression. Returns the leader Value if found, else NULL.
static Value* lvn_find_expr(LVNTable *t, ir_op op, int vn_l, int vn_r) {
    for (int i = 0; i < t->expr_count; i++) {
        if (t->exprs[i].op == op &&
            t->exprs[i].vn_left == vn_l &&
            t->exprs[i].vn_right == vn_r)
        {
            return t->exprs[i].leader;
        }
    }
    return NULL;
}

// Record an expression.
static void lvn_add_expr(LVNTable *t, ir_op op, int vn_l, int vn_r, Value *leader) {
    if (t->expr_count < LVN_MAX) {
        t->exprs[t->expr_count].op        = op;
        t->exprs[t->expr_count].vn_left   = vn_l;
        t->exprs[t->expr_count].vn_right  = vn_r;
        t->exprs[t->expr_count].leader    = leader;
        t->expr_count++;
    }
}

// True if opcode can be value-numbered?
// Excludes (LOAD/STORE), and control flow ops.
static bool is_lvn_candidate(ir_op op) {
    switch (op) {
        case ADD: case SUB: case MUL: case DIV: case MOD:
        case SHL: case SHR:
        case FADD: case FSUB: case FMUL: case FDIV:
        case NEG: case FNEG:
        case ITOF: case FTOI:
        case LT: case LE: case EQ: case NE: case GE: case GT:
        case FLT: case FLE: case FEQ: case FNE: case FGE: case FGT:
        case AND: case OR: case NOT:
            return true;
        default:
            return false;
    }
}

bool opt_local_value_numbering(BasicBlock *bb) {
    bool changed = false;
    LVNTable table;
    lvn_init(&table);
    
    Instruction *inst = bb->head;
    while (inst) {
        Instruction *next = inst->next;
        
        if (!is_lvn_candidate(inst->opcode)) {
            if (!is_void_instruction(inst->opcode))
                lvn_get_vn(&table, &inst->base.base);
            inst = next;
            continue;
        }
        
        int vn_left = -1, vn_right = -1;
        
        if (inst->base.num_operands >= 1) {
            Value *op0 = instruction_get_operand(inst, 0);
            vn_left = lvn_get_vn(&table, op0);
        }
        if (inst->base.num_operands >= 2) {
            Value *op1 = instruction_get_operand(inst, 1);
            vn_right = lvn_get_vn(&table, op1);
        }
        
        // If commutative, order operands by vn
        if (is_commutative(inst->opcode) && vn_left > vn_right) {
            int tmp = vn_left; 
            vn_left = vn_right; 
            vn_right = tmp;
        }
        
        Value *leader = lvn_find_expr(&table, inst->opcode, vn_left, vn_right);
        
        if (leader) {
            // Replace this instruction's result with the leader
            replace_all_uses_with(&inst->base.base, leader);
            erase_instruction(bb, inst);
            changed = true;
        } else {
            // Record new expression
            lvn_get_vn(&table, &inst->base.base);
            lvn_add_expr(&table, inst->opcode, vn_left, vn_right, &inst->base.base);
        }
        
        inst = next;
    }
    
    return changed;
}

// ========== Block Optimizer ========== //

void optimize_block(BasicBlock *bb) {
    if (!bb || !bb->head) return;
    
    bool changed = true;
    int iterations = 0;
    const int MAX_ITER = 16;
    
    while (changed && iterations < MAX_ITER) {
        changed = false;
        iterations++;
        
        if (opt_constant_fold(bb))           changed = true;
        if (opt_algebraic_identities(bb))    changed = true;
        if (opt_strength_reduction(bb))      changed = true;
        if (opt_local_value_numbering(bb))   changed = true;
        if (opt_dead_store_elim(bb))         changed = true;
        if (opt_local_dce(bb))               changed = true;
    }
}

void optimize_function_local(Function *func) {
    BasicBlock *bb = func->head;
    while (bb) {
        optimize_block(bb);
        bb = bb->next;
    }
}

void optimize_program_local(program *prog) {
    Function *func = prog->functions;
    while (func) {
        optimize_function_local(func);
        func = func->next;
    }
}