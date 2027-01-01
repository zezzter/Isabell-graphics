#include "shaderc_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(FILE* f) {
    fputs("Usage: isabell_shaderc [options] input -o output\n"
          "  -O0 | -O | -Os                optimization level\n"
          "  -g                            debug information\n"
          "  --stage=vert|frag|comp         override file extension\n"
          "  --target-env=vulkan1.0|vulkan1.1|vulkan1.2|vulkan1.3\n"
          "  --help                        show this help\n",f);
}
static int stage_kind(const char* stage) {
    if (!strcmp(stage,"vert")) return 0;
    if (!strcmp(stage,"frag")) return 1;
    if (!strcmp(stage,"comp")) return 2;
    return -1;
}
static char* read_source(const char* path,size_t* length) {
    FILE* f=fopen(path,"rb");
    if (!f) { perror(path); return NULL; }
    if (fseek(f,0,SEEK_END)) { fclose(f); return NULL; }
    long n=ftell(f);
    if (n<0 || fseek(f,0,SEEK_SET)) { fclose(f); return NULL; }
    char* data=malloc((size_t)n+1);
    if (!data) { fclose(f); return NULL; }
    if (fread(data,1,(size_t)n,f)!=(size_t)n) { free(data); fclose(f); return NULL; }
    fclose(f); data[n]=0; *length=(size_t)n; return data;
}
int main(int argc,char** argv) {
    const char *input=NULL,*output=NULL,*stage=NULL;
    int optimization=0,debug=0;
    unsigned int version=(1u<<22);
    for (int i=1;i<argc;i++) {
        const char* a=argv[i];
        if (!strcmp(a,"--help")) { usage(stdout); return 0; }
        if (!strcmp(a,"-o")) {
            if (output || ++i>=argc) { usage(stderr); return 2; }
            output=argv[i];
        } else if (!strcmp(a,"-O0")) optimization=0;
        else if (!strcmp(a,"-O")) optimization=2;
        else if (!strcmp(a,"-Os")) optimization=1;
        else if (!strcmp(a,"-g")) debug=1;
        else if (!strncmp(a,"--stage=",8)) stage=a+8;
        else if (!strncmp(a,"--target-env=",13)) {
            const char* v=a+13;
            if (strlen(v)!=9 || strncmp(v,"vulkan1.",8) || v[8]<'0' || v[8]>'3') {
                fprintf(stderr,"Unsupported target: %s\n",v); return 2;
            }
            version=(1u<<22)|((unsigned int)(v[8]-'0')<<12);
        } else if (a[0]=='-' || input) { usage(stderr); return 2; }
        else input=a;
    }
    if (!input || !output || !strcmp(input,output)) { usage(stderr); return 2; }
    if (!stage) { stage=strrchr(input,'.'); if (stage) ++stage; }
    int kind=stage?stage_kind(stage):-1;
    if (kind<0) { fprintf(stderr,"Expected .vert, .frag or .comp, or --stage=...\n"); return 2; }
    size_t length=0; char* source=read_source(input,&length);
    if (!source) { fprintf(stderr,"Cannot read %s\n",input); return 1; }
    shaderc_compiler_t compiler=shaderc_compiler_initialize();
    shaderc_compile_options_t options=shaderc_compile_options_initialize();
    int status=1;
    shaderc_compilation_result_t result=NULL;
    if (!compiler || !options) { fputs("Cannot initialize shaderc\n",stderr); goto done; }
    shaderc_compile_options_set_target_env(options,0,version);
    shaderc_compile_options_set_optimization_level(options,optimization);
    if (debug) shaderc_compile_options_set_generate_debug_info(options);
    result=shaderc_compile_into_spv(compiler,source,length,kind,input,"main",options);
    if (!result) { fputs("Shader compilation failed\n",stderr); goto done; }
    const char* message=shaderc_result_get_error_message(result);
    if (message && *message) fputs(message,stderr);
    if (shaderc_result_get_compilation_status(result)!=0) goto done;
    FILE* f=fopen(output,"wb");
    if (!f) { perror(output); goto done; }
    size_t bytes=shaderc_result_get_length(result);
    int written=fwrite(shaderc_result_get_bytes(result),1,bytes,f)==bytes;
    if (fclose(f)) written=0;
    if (!written) { fprintf(stderr,"Cannot write %s\n",output); goto done; }
    status=0;
done:
    if (result) shaderc_result_release(result);
    if (options) shaderc_compile_options_release(options);
    if (compiler) shaderc_compiler_release(compiler);
    free(source); return status;
}
