#include <stdio.h>

static char mem[30000] = {0};
char *p = mem;
static size_t jump[3000] = {0};

void CreateJumpTable(char *input)
{
    int stack[64];
    int top = -1;
    for (size_t i = 0; input[i]; i++)
    {
        if (input[i] == '[')
        {
            stack[++top] = i;
        }
        else if (input[i] == ']')
        {
            int pop = stack[top--];
            jump[pop] = i;
            jump[i] = pop;
        }
    }
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        return 1;
    }
    char *code = argv[1];
    CreateJumpTable(code);
    for (size_t i = 0; code[i]; i++)
    {
        switch (code[i])
        {
        case '+':
            (*p)++;
            break;

        case '-':
            (*p)--;
            break;
        case '>':
            p++;
            break;
        case '<':
            p--;
            break;
        case '.':
            putchar(*p);
            break;
        case ',':
            *p = getchar();
            break;
        case '[':
            if (!(*p))
            {
                i = jump[i];
            }
            break;
        case ']':
            if(*p){
                i = jump[i];
            }
            break;
        }
    }

    return 0;
}
