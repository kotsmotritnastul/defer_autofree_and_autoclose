// Defer
// =====
// @desc Defer block, autofree, autoclose_file_by_path and autoclose_file_by_fd
// attributes in C (or C++)
// @author: Jonas Everaert (slightly modified for auto file/fd closing with
// google llm and read/tested with
// 'valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes'
// by kotsmotritnastul so dont blame original author if something with autoclose
// will go wrong)
//
// Instructions:
// ------------
// Do this:
//    #define DEFER_IMPL
// before you include this file in *one* C or C++ file to create the
// implementation.
//
// Optional macros before including:
//    #define DEFER_NO_AUTOFREE_IMPL       - avoid importing <stdlib.h>
//    #define DEFER_NO_AUTOCLOSE_FILE_IMPL - avoid importing <stdio.h>
//    #define DEFER_NO_AUTOCLOSE_FD_IMPL   - avoid importing <unistd.h>
//    #define DEFERDEF_STATIC              - make functions static
//    #define DEFER_PREFIX my_prefix_      - add prefix to generated functions

#ifndef _DEFER_H
#define _DEFER_H

#define DEFER_VERSION 2

#ifndef DEFERDEF
#ifdef DEFERDEF_STATIC
#define DEFERDEF static
#else
#define DEFERDEF extern
#endif
#endif

#define _DEFER_CONCAT_IMPL(a, b) a##b
#define _DEFER_CONCAT(a, b) _DEFER_CONCAT_IMPL(a, b)

#ifdef DEFER_PREFIX
#define _DEFER_PREFIX(b) _DEFER_CONCAT(DEFER_PREFIX, b)
#else
#define _DEFER_PREFIX(b) b
#endif

// Attributes for automatic resource cleanup
#define autofree __attribute__((cleanup(_DEFER_PREFIX(autofree_var))))
#define autoclose_file_by_path                                                 \
  __attribute__((cleanup(_DEFER_PREFIX(autoclose_file_by_path_var))))
#define autoclose_file_by_fd                                                   \
  __attribute__((cleanup(_DEFER_PREFIX(autoclose_file_by_fd_var))))

#ifdef __cplusplus
extern "C" {
#endif

// Compiler-specific definitions for defer
#if defined(__GNUC__) && !defined(__clang__)
// GCC/ICC
typedef void (*defer_block)(void);
#define defer_block_create(body)                                               \
  ({                                                                           \
    void __fn__(void) body;                                                    \
    __fn__;                                                                    \
  })
#define defer(body)                                                            \
  defer_block __attribute__((unused))                                          \
  __attribute__((cleanup(_DEFER_PREFIX(do_defer))))                            \
  _DEFER_CONCAT(__defer, __COUNTER__) = defer_block_create(body)
#elif defined(__clang__)
// Clang/zig cc
typedef void (^defer_block)(void);
#define defer_block_create(body) ^body
#define defer(body)                                                            \
  defer_block __attribute__((unused))                                          \
  __attribute__((cleanup(_DEFER_PREFIX(do_defer))))                            \
  _DEFER_CONCAT(__defer, __COUNTER__) = defer_block_create(body)
#else
#error "Compiler not compatible with defer library"
#endif

// Function declarations
DEFERDEF void _DEFER_PREFIX(do_defer)(defer_block *ptr);
DEFERDEF void _DEFER_PREFIX(autofree_var)(void *ptr);
DEFERDEF void _DEFER_PREFIX(autoclose_file_by_path_var)(void *ptr);
DEFERDEF void _DEFER_PREFIX(autoclose_file_by_fd_var)(int *fd);

#ifdef DEFER_IMPL

// 1. Defer implementation
DEFERDEF void _DEFER_PREFIX(do_defer)(defer_block *ptr) {
  if (ptr && *ptr) {
    (*ptr)();
  }
}

// 2. Autofree implementation
#ifndef DEFER_NO_AUTOFREE_IMPL
#include <stdlib.h>

DEFERDEF void _DEFER_PREFIX(autofree_var)(void *ptr) {
  void *p = *(void **)ptr;
  if (p != NULL) {
    free(p);
  }
}
#endif // DEFER_NO_AUTOFREE_IMPL

// 3. Autoclose FILE* implementation
#ifndef DEFER_NO_AUTOCLOSE_FILE_IMPL
#include <stdio.h>

DEFERDEF void _DEFER_PREFIX(autoclose_file_by_path_var)(void *ptr) {
  FILE *fp = *(FILE **)ptr;
  if (fp != NULL) {
    fclose(fp);
  }
}
#endif // DEFER_NO_AUTOCLOSE_FILE_IMPL

// 4. Autoclose file descriptor (int) implementation
#ifndef DEFER_NO_AUTOCLOSE_FD_IMPL
#include <unistd.h>

DEFERDEF void _DEFER_PREFIX(autoclose_file_by_fd_var)(int *fd) {
  if (fd != NULL && *fd >= 0) {
    close(*fd);
  }
}
#endif // DEFER_NO_AUTOCLOSE_FD_IMPL

#endif // DEFER_IMPL

#ifdef __cplusplus
}
#endif

#endif // _DEFER_H
