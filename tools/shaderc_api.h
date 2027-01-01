#ifndef ISABELL_SHADERC_API_H_
#define ISABELL_SHADERC_API_H_
/* Minimal declarations for the public shaderc C ABI. This keeps the optional
   command-line tool buildable with runtime-only shaderc installations. */
#include <stddef.h>
typedef struct shaderc_compiler* shaderc_compiler_t;
typedef struct shaderc_compile_options* shaderc_compile_options_t;
typedef struct shaderc_compilation_result* shaderc_compilation_result_t;
extern shaderc_compiler_t shaderc_compiler_initialize(void);
extern void shaderc_compiler_release(shaderc_compiler_t);
extern shaderc_compile_options_t shaderc_compile_options_initialize(void);
extern void shaderc_compile_options_release(shaderc_compile_options_t);
extern void shaderc_compile_options_set_optimization_level(shaderc_compile_options_t,int);
extern void shaderc_compile_options_set_generate_debug_info(shaderc_compile_options_t);
extern void shaderc_compile_options_set_target_env(shaderc_compile_options_t,int,unsigned int);
extern shaderc_compilation_result_t shaderc_compile_into_spv(shaderc_compiler_t,const char*,size_t,
    int,const char*,const char*,const shaderc_compile_options_t);
extern int shaderc_result_get_compilation_status(const shaderc_compilation_result_t);
extern const char* shaderc_result_get_error_message(const shaderc_compilation_result_t);
extern const char* shaderc_result_get_bytes(const shaderc_compilation_result_t);
extern size_t shaderc_result_get_length(const shaderc_compilation_result_t);
extern void shaderc_result_release(shaderc_compilation_result_t);
#endif
