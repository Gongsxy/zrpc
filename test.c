#include <stdio.h>
#include <string.h>

void zrpc_head_generate(FILE *fp, char *name){

    char line[1024] = {0};
    long pos = 0;

    rewind(fp);

    while(1){

        pos = ftell(fp);

        if(pos == -1) return;

        if(fgets(line, sizeof(line), fp) == NULL) break;

        if(strncmp(line, "#endif", 6) == 0){

            if(fgetc(fp) != EOF || ferror(fp)) return;

            if(fseek(fp, pos, SEEK_SET) != 0) return;

            fprintf(fp, "%s;\n", name);
            fprintf(fp, "#endif\n");

            break;
        }
    }
}

int main(){

    FILE *fp = fopen("test.h", "r+");

    if(!fp){
        perror("fopen");
        return -1;
    }

    zrpc_head_generate(fp, "int multiply(int a, int b)");

    zrpc_head_generate(fp, "int divide(int a, int b)");

    fclose(fp);

    return 0;
}