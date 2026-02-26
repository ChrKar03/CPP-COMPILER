#include "cfg.h"
#include "utils.h"
#include <assert.h>

// ========== BasicBlock Operations ========== //

BasicBlock* create_basic_block(Function *parent, const char *name) {
    BasicBlock *bb = xxx_malloc(sizeof(BasicBlock));
    
    bb->base.kind = V_BasicBlock;
    bb->base.type = TYPE_Void;
    bb->base.name = name ? strdup(name) : NULL;
    bb->base.use_list = NULL;
    memset(&bb->base.data, 0, sizeof(bb->base.data));
    
    bb->parent = parent;
    bb->head = NULL;
    bb->tail = NULL;
    bb->next = NULL;
    
    bb->successors[0] = NULL;
    bb->successors[1] = NULL;
    bb->num_successors = 0;
    bb->predecessors = NULL;
    bb->num_predecessors = 0;
    
    return bb;
}

void bb_append_instruction(BasicBlock *bb, Instruction *inst) {
    inst->parent = bb;
    inst->next = NULL;
    
    if (!bb->head) {
        inst->prev = NULL;
        bb->head = bb->tail = inst;
    } else {
        inst->prev = bb->tail;
        bb->tail->next = inst;
        bb->tail = inst;
    }
}

void bb_remove_instruction(BasicBlock *bb, Instruction *inst) {
    if (inst->prev)
        inst->prev->next = inst->next;
    else
        bb->head = inst->next;
    
    if (inst->next)
        inst->next->prev = inst->prev;
    else
        bb->tail = inst->prev;
    
    inst->next = NULL;
    inst->prev = NULL;
    inst->parent = NULL;
}

// ========== Function Operations ========== //

Function* create_function(const char *name, ValueType return_type, int num_params) {
    Function *f = xxx_malloc(sizeof(Function));
    
    f->base.kind = V_Function;
    f->base.type = TYPE_Void;
    f->base.name = strdup(name);
    f->base.use_list = NULL;
    memset(&f->base.data, 0, sizeof(f->base.data));
    
    f->return_type = return_type;
    f->num_params = num_params;
    f->params = num_params > 0 ? xxx_calloc(num_params, sizeof(Value*)) : NULL;
    f->head = NULL;
    f->tail = NULL;
    f->next = NULL;
    
    return f;
}

void function_add_basic_block(Function *f, BasicBlock *bb) {
    bb->parent = f;
    bb->next = NULL;
    if (!f->head) {
        f->head = f->tail = bb;
    } else {
        f->tail->next = bb;
        f->tail = bb;
    }
}

void function_set_param(Function *f, int index, Value *param) {
    if (index < f->num_params) {
        f->params[index] = param;
    }
}

// ========== CFG Construction ========== //

void build_cfg(Function *func) {
    BasicBlock *flat_bb = func->head;     // single flat block
    Instruction *inst = flat_bb->head;    
    
    // Detach instructions from flat block
    flat_bb->head = flat_bb->tail = NULL;
    
    // Clear function's block list
    func->head = func->tail = NULL;
    
    // Re-add the entry block (for instructions before the first LABEL)
    function_add_basic_block(func, flat_bb);
    BasicBlock *current_bb = flat_bb;

    int dead_counter = 0;
    
    while (inst) {
        Instruction *next = inst->next;
        
        inst->next = NULL;
        inst->prev = NULL;
        
        if (inst->opcode == LABEL) {

            Value *bb_val = instruction_get_operand(inst, 0);
            assert(bb_val && bb_val->kind == V_BasicBlock);
            
            BasicBlock *labeled_bb = (BasicBlock *)bb_val;
            
            function_add_basic_block(func, labeled_bb);
            current_bb = labeled_bb;
            
        } else {
            if (current_bb->tail && is_terminator(current_bb->tail->opcode)) {
                char name[32];
                snprintf(name, 32, "dead.%d", dead_counter++);
                BasicBlock *dead_bb = create_basic_block(func, name);
                function_add_basic_block(func, dead_bb);
                current_bb = dead_bb;
            }
            
            bb_append_instruction(current_bb, inst);
        }
        
        inst = next;
    }
    
    recompute_cfg_edges(func);
}

// ========== Build CFG for entire program ========== //

void build_program_cfg(program *prog) {
    Function *func = prog->functions;
    while (func) {
        build_cfg(func);
        func = func->next;
    }
}

// ========== Edge Recomputation ========== //

void recompute_cfg_edges(Function *func) {
    BasicBlock *bb = func->head;
    while (bb) {
        bb->successors[0] = NULL;
        bb->successors[1] = NULL;
        bb->num_successors = 0;
        
        Instruction *last = bb->tail;
        
        if (last && last->opcode == JUMP) {
            Value *target = instruction_get_operand(last, 0);
            bb->successors[0] = (BasicBlock *)target;
            bb->num_successors = 1;
        } else if (last && last->opcode == BR) {
            Value *true_target  = instruction_get_operand(last, 1);
            Value *false_target = instruction_get_operand(last, 2);
            bb->successors[0] = (BasicBlock *)true_target;
            bb->successors[1] = (BasicBlock *)false_target;
            bb->num_successors = 2;
        } else if (last && (last->opcode == RET || last->opcode == RETV)) {
            bb->num_successors = 0;
        } else {
            // empty block or block ending with non-terminator
            if (bb->next) {
                bb->successors[0] = bb->next;
                bb->num_successors = 1;
            }
        }
        
        bb = bb->next;
    }
    
    // ========== Predecessors from successors (3-pass) ========== //
    bb = func->head;
    while (bb) {
        free(bb->predecessors);
        bb->predecessors = NULL;
        bb->num_predecessors = 0;
        bb = bb->next;
    }

    bb = func->head;
    while (bb) {
        for (int i = 0; i < bb->num_successors; i++)
            bb->successors[i]->num_predecessors++;
        bb = bb->next;
    }

    bb = func->head;
    while (bb) {
        if (bb->num_predecessors > 0)
            bb->predecessors = xxx_calloc(bb->num_predecessors, sizeof(BasicBlock*));
        bb->num_predecessors = 0;   
        bb = bb->next;
    }

    bb = func->head;
    while (bb) {
        for (int i = 0; i < bb->num_successors; i++) {
            BasicBlock *succ = bb->successors[i];
            succ->predecessors[succ->num_predecessors++] = bb;
        }
        bb = bb->next;
    }
}


static void replace_br_with_jump(BasicBlock *bb, Instruction *br,
                                 BasicBlock *keep_target) {
    // new JUMP
    Instruction *jmp = create_instruction(JUMP, TYPE_Void, 1, NULL);
    instruction_set_operand(jmp, 0, &keep_target->base);
    
    // replace br in the list
    jmp->parent = bb;
    jmp->next = br->next;
    jmp->prev = br->prev;
    if (br->prev) br->prev->next = jmp;
    else bb->head = jmp;
    if (br->next) br->next->prev = jmp;
    else bb->tail = jmp;
    
    // Detach old BR
    instruction_detach_operands(br);
    br->prev = NULL;
    br->next = NULL;
    br->parent = NULL;
}

// ========== Pass 1: Dead Block Elimination ========== //

// Remove blocks with no predecessors, except the entry block
bool cfg_eliminate_dead_blocks(Function *func) {
    bool changed = false;
    
    BasicBlock *prev = func->head;   
    BasicBlock *bb = prev->next;     
    
    while (bb) {
        BasicBlock *next = bb->next;
        
        if (bb->num_predecessors == 0) {
            // Unlink from function's block list
            prev->next = next;
            if (func->tail == bb)
                func->tail = prev;

            changed = true;
        } else {
            prev = bb;
        }
        
        bb = next;
    }
    
    return changed;
}

// ========== Pass 2: Block Merging ========== //

// If block A has exactly one successor B (via JUMP), and B has exactly
// one predecessor (A), merge B into A:
bool cfg_merge_blocks(Function *func) {
    bool changed = false;
    
    BasicBlock *bb = func->head;
    while (bb) {
        if (bb->num_successors != 1) { bb = bb->next; continue; }
        if (!bb->tail || bb->tail->opcode != JUMP) { bb = bb->next; continue; }
        
        BasicBlock *succ = bb->successors[0];
        
        if (!succ || succ->num_predecessors != 1) { bb = bb->next; continue; }
        
        // dont merge with itself
        if (succ == bb) { bb = bb->next; continue; }
         
        // Remove bb's w JUMP instruction
        Instruction *jmp = bb->tail;
        instruction_detach_operands(jmp);
        if (jmp->prev) {
            jmp->prev->next = NULL;
            bb->tail = jmp->prev;
        } else {
            bb->head = bb->tail = NULL;
        }
        
        // Append succ instr to bb
        if (succ->head) {
            Instruction *inst = succ->head;
            while (inst) {
                inst->parent = bb;    
                inst = inst->next;
            }
            
            if (bb->tail) {
                bb->tail->next = succ->head;
                succ->head->prev = bb->tail;
                bb->tail = succ->tail;
            } else {
                bb->head = succ->head;
                bb->tail = succ->tail;
            }
        }
        
        // Remove succ from function's block list
        BasicBlock *p = func->head;
        while (p && p->next != succ) p = p->next;
        if (p) {
            p->next = succ->next;
            if (func->tail == succ)
                func->tail = p;
        }
        
        changed = true;
        // check if bb can merge with its new successor
    }
    
    return changed;
}

// ========== Pass 3: Jump Threading ========== //

// If bb contains only a single JUMP, return its destination. Otherwise NULL.
static BasicBlock* get_passthrough_target(BasicBlock *bb) {
    if (!bb) return NULL;
    if (!bb->head || bb->head != bb->tail) return NULL;
    if (bb->head->opcode != JUMP) return NULL;
    Value *target = instruction_get_operand(bb->head, 0);
    return (BasicBlock *)target;
}

// Follow a chain of passthroughs to the final destination.
static BasicBlock* follow_passthroughs(BasicBlock *bb) {
    int hops = 0;
    BasicBlock *target;
    while ((target = get_passthrough_target(bb)) != NULL && hops < 64) {
        if (target == bb) break;   // self-loop
        bb = target;
        hops++;
    }
    return bb;
}

bool cfg_thread_jumps(Function *func) {
    bool changed = false;
    
    BasicBlock *bb = func->head;
    while (bb) {
        Instruction *last = bb->tail;
        if (!last) { bb = bb->next; continue; }
        
        if (last->opcode == JUMP) {
            BasicBlock *target = (BasicBlock *)instruction_get_operand(last, 0);
            BasicBlock *final = follow_passthroughs(target);

            if (final != target) {
                instruction_replace_operand(last, 0, &final->base);
                changed = true;
            }

        } else if (last->opcode == BR) {
            // Thread true target
            BasicBlock *true_target = (BasicBlock *)instruction_get_operand(last, 1);
            BasicBlock *true_final = follow_passthroughs(true_target);
            if (true_final != true_target) {
                instruction_replace_operand(last, 1, &true_final->base);
                changed = true;
            }

            // Thread false target
            BasicBlock *false_target = (BasicBlock *)instruction_get_operand(last, 2);
            BasicBlock *false_final = follow_passthroughs(false_target);
            if (false_final != false_target) {
                instruction_replace_operand(last, 2, &false_final->base);
                changed = true;
            }
        }
        
        bb = bb->next;
    }
    
    return changed;
}

// ========== Pass 4: Constant Branch Simplification ========== //

bool cfg_simplify_branches(Function *func) {
    bool changed = false;
    
    BasicBlock *bb = func->head;
    while (bb) {
        BasicBlock *next_bb = bb->next;
        Instruction *last = bb->tail;
        
        if (!last || last->opcode != BR) { bb = next_bb; continue; }
        
        Value *cond        = instruction_get_operand(last, 0);
        BasicBlock *true_t = (BasicBlock *)instruction_get_operand(last, 1);
        BasicBlock *false_t = (BasicBlock *)instruction_get_operand(last, 2);
        
        // Case 1: br cond, X, X -> jump X 
        if (true_t == false_t) {
            replace_br_with_jump(bb, last, true_t);
            changed = true;
            bb = next_bb;
            continue;
        }
        
        // Case 2: br const, X, Y -> jump X or jump Y
        if (cond && cond->kind == V_Constant &&
            (cond->type == TYPE_I32 || cond->type == TYPE_I1 ||
             cond->type == TYPE_I8)) {
            int cv = cond->data.constant.val.i_val;
            BasicBlock *keep = cv ? true_t : false_t;

            replace_br_with_jump(bb, last, keep);
            changed = true;
        }
        
        bb = next_bb;
    }
    
    return changed;
}

// ========== SimplifyCFG Wrapper ========== //

void cfg_simplify(Function *func) {
    bool changed = true;

    while (changed) {
        changed = false;
        
        // Simplify constant branches first
        if (cfg_simplify_branches(func)) {
            recompute_cfg_edges(func);
            changed = true;
        }
        
        // Thread jumps
        if (cfg_thread_jumps(func)) {
            recompute_cfg_edges(func);
            changed = true;
        }
        
        // Kill unreachable blocks
        if (cfg_eliminate_dead_blocks(func)) {
            recompute_cfg_edges(func);
            changed = true;
        }
        
        // Merge linear chains
        if (cfg_merge_blocks(func)) {
            recompute_cfg_edges(func);
            changed = true;
        }
    }
}

void cfg_simplify_program(program *prog) {
    Function *func = prog->functions;
    while (func) {
        cfg_simplify(func);
        func = func->next;
    }
}

// ========== Program Destruction ========== //

void program_destroy(program *prog) {
    if (!prog) return;

    // free global entries
    global_entry *lists[3] = {
        prog->data_globals, prog->bss_globals, prog->rodata_globals
    };
    for (int l = 0; l < 3; l++) {
        global_entry *e = lists[l];
        while (e) {
            global_entry *en = e->next;
            value_free(e->global_val);
            free(e);
            e = en;
        }
    }

    // free functions
    Function *func = prog->functions;
    while (func) {
        Function *fn = func->next;

        // free argument Values stored in params[]
        for (int i = 0; i < func->num_params; i++)
            value_free(func->params[i]);
        free(func->params);

        // free basic blocks and their instructions
        BasicBlock *bb = func->head;
        while (bb) {
            BasicBlock *bn = bb->next;
            free(bb->predecessors);
            Instruction *inst = bb->head;
            while (inst) {
                Instruction *in = inst->next;
                instruction_free(inst);
                inst = in;
            }
            free(bb->base.name);
            free(bb);
            bb = bn;
        }

        free(func->base.name);
        free(func);
        func = fn;
    }

    free(prog);
}

// ========== Debug: Print CFG edges ========== //

void print_cfg_edges(Function *func) {
    printf("\n; CFG edges for @%s:\n", func->base.name);
    
    BasicBlock *bb = func->head;
    while (bb) {
        const char *name = bb->base.name ? bb->base.name : "???";
        
        // Print predecessors
        printf(";   %s: preds=[", name);
        for (int i = 0; i < bb->num_predecessors; i++) {
            if (i > 0) printf(", ");
            printf("%s", bb->predecessors[i]->base.name ? 
                         bb->predecessors[i]->base.name : "???");
        }
        printf("]  succs=[");
        for (int i = 0; i < bb->num_successors; i++) {
            if (i > 0) printf(", ");
            printf("%s", bb->successors[i]->base.name ? 
                         bb->successors[i]->base.name : "???");
        }
        printf("]\n");
        
        bb = bb->next;
    }
}