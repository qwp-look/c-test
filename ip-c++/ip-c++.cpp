#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main()
{
    printf("========== IP Address Modifier Tool ==========\n");
    printf("Network test: http://47.112.0.197/\n");
    printf("Expected: 404 Not Found\n\n");

    while (1)
    {
        printf("Menu:\n");
        printf("1. Set IP manually\n");
        printf("2. Test network (ping 8.8.8.8)\n");
        printf("3. Test URL (curl)\n");
        printf("0. Exit\n");
        printf("\nEnter choice: ");
        fflush(stdout);

        int choice;
        if (scanf("%d", &choice) != 1)
        {
            printf("Invalid input!\n");
            while (getchar() != '\n')
                ;
            continue;
        }

        if (choice == 0)
        {
            printf("Goodbye!\n");
            break;
        }
        else if (choice == 1)
        {
            printf("\nEnter IP address (e.g. 192.168.1.1): ");
            fflush(stdout);
            char ip[100];
            if (fgets(ip, sizeof(ip), stdin) != NULL)
            {
                ip[strcspn(ip, "\n")] = 0;
                printf("You entered: %s\n", ip);
                printf("Note: IP changes require admin/root privileges\n\n");
            }
        }
        else if (choice == 2)
        {
            printf("\nTesting network (ping 8.8.8.8)...\n");
            fflush(stdout);
            int result = system("ping -n 1 8.8.8.8 >nul 2>&1");
            if (result == 0)
            {
                printf("Result: Network is OK!\n\n");
            }
            else
            {
                printf("Result: Network test failed!\n\n");
            }
        }
        else if (choice == 3)
        {
            printf("\nTesting website (http://47.112.0.197/)...\n");
            printf("(Make sure curl is installed)\n");
            fflush(stdout);
            int result = system("curl -s -m 3 http://47.112.0.197/ >nul 2>&1");
            if (result == 0)
            {
                printf("Result: Website is accessible!\n\n");
            }
            else
            {
                printf("Result: Website not accessible or curl not found!\n\n");
            }
        }
        else
        {
            printf("Invalid choice! Try again.\n\n");
        }
    }

    return 0;
}
