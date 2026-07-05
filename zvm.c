#include "zvm.h"

bool zvm_init(zvm_vm_t *vm){
    vm->cpu.IP = 0;
    vm->cpu.IR = NULL;

    vm->cpu.R[0] = 0;
    vm->cpu.R[1] = 0;
    vm->cpu.R[2] = 0;
    vm->cpu.R[3] = 0;

    vm->cpu.FLAGS  = 0;
    vm->cpu.SP = -1;

    return zvm_init_io(vm);
}

void zvm_release(zvm_vm_t *vm){
    vm->cpu.IP = 0;
    vm->cpu.IR = NULL;

    vm->cpu.R[0] = 0;
    vm->cpu.R[1] = 0;
    vm->cpu.R[2] = 0;
    vm->cpu.R[3] = 0;

    vm->cpu.FLAGS  = 0;
    vm->cpu.SP = -1;
}

static bool zvm_init_io(zvm_vm_t *vm){
    vm->io_devices[0] = &keyboard;
    vm->io_devices[1] = &screen;
    vm->io_devices[2] = NULL;
    vm->io_devices[3] = NULL;
    return true;
}

/* raise exception */
static bool zvm_fetch(zvm_vm_t *vm){
    vm->cpu.IR = &vm->program.instructions[vm->cpu.IP];
    vm->cpu.IP++;
    return true;
}

static bool zvm_decode(zvm_vm_t* vm){
    /* input */
    uint8_t val0 = vm->cpu.IR->operands[0].value;
    uint8_t val1 = vm->cpu.IR->operands[1].value;
    uint8_t val2 = vm->cpu.IR->operands[2].value;

    switch(vm->cpu.IR->metadata->handler.type){
        case ZVM_INST_HANDLER_TYPE_RRR:
            if(val0 >= ZVM_RX_REGISTERS_COUNT
               || val1 >= ZVM_RX_REGISTERS_COUNT
               || val2 >= ZVM_RX_REGISTERS_COUNT){
                zvm_raise(vm, DECODE, INVALID_REGISTER)
                return false;
            }
        break;
         
        case ZVM_INST_HANDLER_TYPE_RI:
            if(val0 >= ZVM_RX_REGISTERS_COUNT
            //    || val1 >= 256
               || val2 != 0){
                zvm_raise(vm, DECODE, BAD_INSTRUCTION)
                return false;
            }
        break;
        case ZVM_INST_HANDLER_TYPE_RM:
            if(val0 >= ZVM_RX_REGISTERS_COUNT
               || val1 >= ZVM_PROGRAM_DEFAULT_DATA_SEGMENT_SIZE
               || val2 != 0){
                zvm_raise(vm, DECODE, BAD_INSTRUCTION)
                return false;
            }
        break;
        case ZVM_INST_HANDLER_TYPE_RR:
            if(val0 >= ZVM_RX_REGISTERS_COUNT
               || val1 >= ZVM_RX_REGISTERS_COUNT
               || val2 != 0){
                zvm_raise(vm, DECODE, BAD_INSTRUCTION)
                return false;
            }
        break;
        case ZVM_INST_HANDLER_TYPE_R:
            if(val0 >= ZVM_RX_REGISTERS_COUNT
               || val1 != 0
               || val2 != 0){
                zvm_raise(vm, DECODE, BAD_INSTRUCTION)
                return false;
            }
        break;

    }

    return true;
}

static bool zvm_execute(zvm_vm_t* vm){

    int8_t instruction_index = vm->cpu.IR->metadata->handler.type;
    if(instruction_index >= ZVM_INSTRUCTION_HANDLERS_COUNT){
        zvm_raise(vm, EXECUTE, EXECUTE);
        return false;
    }
    
    zfn_instruction_handler_t handler = (zfn_instruction_handler_t)vm->cpu.IR->metadata->handler.handler;
    bool instruction_result = false;

    instruction_result = handler(vm, vm->cpu.IR->operands[0].value,
                                 vm->cpu.IR->operands[1].value,
                                 vm->cpu.IR->operands[2].value);

    return instruction_result;
}

bool zvm_except(zvm_vm_t* vm){
    if(vm->has_exception){
        int8_t code = zvm_exception_get_code(vm);

        if(zvm_exception_is_handler(code)){
            return exception_handlers[code]
                            .handler(ZVM_EXCEPTION_HANDLER_FUNCTION_ARGS);
        }else{
            fprintf(stderr, "Invalid exception handler code\n");
            return false;
        }
    }
    
    return true;
}

int zvm_run(zvm_vm_t *vm){    
    /* execution */
    while(zvm_has_next_instruction(vm)){
        /* fetch */
        if(!zvm_fetch(vm)){
            zvm_raise(vm, FETCH, FETCH)
            goto zvm_catch;
        }
        /* decode  */
        if(!zvm_decode(vm)){
            zvm_raise(vm, DECODE, DECODE)
            goto zvm_catch;
        }
        /* execute */
        if(!zvm_execute(vm)){
            goto zvm_catch;
        }
        continue;
    /* exception handling */
    zvm_catch:
        if(!zvm_except(vm)){
            break;
        }else{
            zvm_exception_reset(vm)
        }
    }

    if(vm->has_exception){
        fprintf(stderr, "Exception(%d): %s\n", vm->exception_metadata.code,
                    exception_handlers[vm->exception_metadata.code].message);
    }

    /* finalization */
    return 0;
}


bool zvm_load_program(zvm_vm_t* vm, blb_blob_t * code){
    if(vm == NULL || code == NULL){
        return false;
    }

    if(code->block->size == 0){
        return true;
    }

    if(((code->block->size  % ZVM_INSTRUCTION_SIZE) != 0)){
        zvm_raise(vm, LOAD, LOAD_PROGRAM)
        return false;
    }

    uint8_t instructions_count = code->block->size  / ZVM_INSTRUCTION_SIZE;
    uint8_t instruction_index = 0;
    uint8_t opcode = 0, left_operand = 0, right_operand = 0, output_operand = 0;


    if(instructions_count > ZVM_MAX_INSTRUCTIONS_COUNT){
        zvm_raise(vm, LOAD, LOAD_PROGRAM)
        return false;
    }

    vm->program.instructions_count = instructions_count;
    vm->program.data_count = 0;
    vm->program.stack_counts = 0;

    vm->program.data = *(blb_blob_create(ZVM_PROGRAM_DEFAULT_DATA_SEGMENT_SIZE, 1));
    vm->program.stack = *(blb_blob_create(ZVM_PROGRAM_DEFAULT_STACK_SEGMENT_SIZE, 1));
    vm->program.code = *(code);


    for(int i = 0; i < code->block->size; i+= ZVM_INSTRUCTION_SIZE){
        blb_blob_step(code, 1);
        blb_blob_get(code, &opcode);

        blb_blob_step(code, 1);
        blb_blob_get(code, &left_operand ); 
        
        blb_blob_step(code, 1);
        blb_blob_get(code, &right_operand);
        
        blb_blob_step(code, 1);
        blb_blob_get(code, &output_operand);        


        instruction_index = (i / ZVM_INSTRUCTION_SIZE);

        vm->program.instructions[instruction_index].metadata = 
            (zvm_instruction_metadata_t*)&instruction_handlers[opcode];
        vm->program.instructions[instruction_index].operands[0].metadata =
            (zvm_operand_metadata_t*)&instruction_handlers[opcode].operands[0];
        vm->program.instructions[instruction_index].operands[1].metadata =
            (zvm_operand_metadata_t*)&instruction_handlers[opcode].operands[1];
        vm->program.instructions[instruction_index].operands[2].metadata =
            (zvm_operand_metadata_t*)&instruction_handlers[opcode].operands[2];

        vm->program.instructions[instruction_index].operands[0].value = left_operand;
        vm->program.instructions[instruction_index].operands[1].value = right_operand;
        vm->program.instructions[instruction_index].operands[2].value = output_operand;
    }
    return true;
}

int zvm_main(zvm_vm_t *vm, blb_blob_t * code){
    int result = 0;
    if(!zvm_init(vm)){
        zvm_raise(vm, VM, VM_INIT)
        return false;
    }

    if(!zvm_load_program(vm, code)){
        zvm_except(vm);
    }

    result = zvm_run(vm);
    zvm_release(vm);
    return result;
}