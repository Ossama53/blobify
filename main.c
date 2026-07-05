#include "zvm.h"

int main(void){
    zvm_vm_t vm;

    blb_blob_t * code =  blb_blob_create(12,1);
    uint8_t program_size = 12;

    uint8_t program [] = {
        //2, R0, 'S', 0,
        //3, R0, 10, 0,
        // 4, R1, 5, 0,
        2, R2, 65, 0,
        //2, R3, 'A', 0,
        7, R2, 0, 0,
        8, R3, 0, 0,
        //8, R3, 0, 0,
        // 2, R2, 1, 0,
        // 12, R0, R1, R2,
    }; 
    
    blb_blob_write(code, program, 12);
    code->cursor->offset= -1;

    // uint8_t program [] = {
    //     2, R0, 'Z', 0,
    //     7, R0, 0, 0,
    //     2, R0, ZVM_IO_PORT_SCREEN, 0,
    //     2, R1, ZVM_IO_SERVICE_SCREEN_WRITE_CHARACTER, 0,
    //     2, R2, 1, 0,
    //     12, R0, R1, R2,
    // };

    return zvm_main(&vm, code);
}
