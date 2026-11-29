#include "sh1106.h"

int main(void)
{
    SH1106_Init();
    SH1106_SetCursor(0, 0);
    SH1106_WriteString("Hello STM32!\nToi la meo");
    
    while(1)
    {

    }
    return 0;

}