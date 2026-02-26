#ifndef __CFG_LOCAL_OPT_H__
#define __CFG_LOCAL_OPT_H__

#include "cfg.h"

// ========== Individual Passes ========== //

bool opt_constant_fold(BasicBlock *bb);
bool opt_algebraic_identities(BasicBlock *bb);
bool opt_strength_reduction(BasicBlock *bb);
bool opt_local_dce(BasicBlock *bb);
bool opt_dead_store_elim(BasicBlock *bb);
bool opt_local_value_numbering(BasicBlock *bb);

// ========== Wrappers ========== //

void optimize_block(BasicBlock *bb);

void optimize_function_local(Function *func);
void optimize_program_local(program *prog);

#endif