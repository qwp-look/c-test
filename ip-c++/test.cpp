#include <stdio.h>
#include <stdlib.h>

int main()
{
    FILE *fp = fopen("test_output.txt", "w");
    fprintf(fp, "Program started successfully!\n");
    fprintf(fp, "IP Address Modifier Tool\n\n");

    fprintf(fp, "Menu:\n");
    fprintf(fp, "1. Test network\n");
    fprintf(fp, "2. Exit\n");
    fprintf(fp, "Enter choice: ");

    int choice = 0;
    scanf("%d", &choice);

    if (choice == 1)
    {
        fprintf(fp, "\nPinging 8.8.8.8...\n");
        fflush(fp);
        int result = system("ping -n 1 8.8.8.8 >nul 2>&1");
        if (result == 0)
        {
            fprintf(fp, "Network OK!\n");
        }
        else
        {
            fprintf(fp, "Network failed!\n");
        }
    }
    else
    {
        fprintf(fp, "\nExit\n");
    }

    fprintf(fp, "\nDone!\n");
    fclose(fp);

    printf("Test output written to test_output.txt\n");
    printf("Press Enter to exit...\n");
    getchar();

    return 0;
}
