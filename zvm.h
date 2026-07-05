#ifndef __ZVM_H__
#define __ZVM_H__

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>
#include "blobify.h"
#include "zvm_types.h"
#include "zvm_api.h"

/* ZVM */
bool zvm_init(zvm_vm_t *vm); /* zvm_boot */
void zvm_release(zvm_vm_t *vm);

static bool zvm_init_io(zvm_vm_t *vm);

bool zvm_load_program(zvm_vm_t* vm, blb_blob_t * code);

static bool zvm_fetch(zvm_vm_t *vm);
static bool zvm_decode(zvm_vm_t *vm);
static bool zvm_execute(zvm_vm_t *vm);

bool zvm_except(zvm_vm_t *vm);

int zvm_run(zvm_vm_t *vm);
int zvm_main(zvm_vm_t *vm, blb_blob_t * code);

#endif