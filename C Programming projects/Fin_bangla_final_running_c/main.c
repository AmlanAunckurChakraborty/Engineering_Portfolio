#include<stdio.h>
#include<stdlib.h>
#include<stdint.h>
#include<string.h>
#include<math.h>
#include<sys/stat.h>
#include<unistd.h>
#include<errno.h>

#include<sys/types.h>
#include<winsock2.h>

#include <mysql.h>

#pragma comment(lib,"ws2_32.lib") //Windows socket Library

#define NUM_VALUES 255

int main()
{
    WSADATA wsa;
    int server_socket, client_socket;
    struct sockaddr_in server_address;

    //DATA SEND TO SERVER
    SOCKET network_socket;
    struct sockaddr_in server;

    unsigned char ucResponse[1020] = {0};
    int receive_size;
    int qstate = 0;

    //Initialising WINSOCK
    printf("\nInitialising Winsock...");
    if (WSAStartup(MAKEWORD(2,2),&wsa) != 0)
    {
        printf("Failed. Error Code : %d",WSAGetLastError());
        return 1;
    }
    printf("Initialised.\n");

    //DATA RECEIVE FROM PLC
    //socket creation
    if((server_socket = socket(AF_INET ,SOCK_STREAM ,0 )) < 0)
        printf("Could not create socket\n");
    else
        printf("Socket created.\n");

    //Prepare the sockaddr_in structure
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = inet_addr("192.168.101.157");
    server_address.sin_port = htons(2070);

    //Bind the socket with address
    if(bind(server_socket ,(struct sockaddr *)&server_address ,sizeof(server_address)) < 0)
        printf("Binding failed\n");
    else
        printf("Binding done\n");

    //Listen to incoming connections
    if (listen(server_socket, 5) < 0)
        printf("listen function failed\n");
    else
        printf("Listening on socket...\n");

    //Accept and incoming connection
    puts("Waiting for incoming connections...");

    if((client_socket = accept(server_socket, NULL, NULL)) < 0)
        printf("accept failed\n");
    else
        printf("Client accepted.\n");

    //Mysql DATAbase connection
    MYSQL *cona = mysql_init(NULL);

    if (cona == NULL) {
        fprintf(stderr, "mysql_init() failed\n");
        return 1;
    }

    if (mysql_real_connect(cona, "38.46.220.25", "pinakie1_admin", "piNaki##2024@@", "pinakie1_fin",3306, NULL, 0) == NULL)
    {
        fprintf(stderr, "mysql_real_connect() failed: %s\n", mysql_error(cona));
        mysql_close(cona);
        return 1;
    }

    printf("Connected to MySQL database!\n");

    // Receive data from PLC
    while (1) {
        receive_size = recv(client_socket, ucResponse, sizeof(ucResponse), 0);

        // Check receive size
        if (receive_size < 0) {
            printf("Receive failed\n");
        } else if (receive_size == 0) {
            printf("Nothing to receive\n");
        } else {
            printf("Query received %d bytes\n", receive_size);

            // Extract floating-point values and build string
            float float_array[NUM_VALUES];
            int num_extracted = 0;

            char sql_string[10200] = "INSERT INTO `data` (`1V1L`, `1C1`, `1KW1`, `1PF1`, `1V2L`, `1C2`, `1KW2`, `1PF2`, `1V3L`, `1C3`, `1KW3`, `1PF3`, `1V12`, `1V23`, `1V31`, `2V1L`, `2C1`, `2KW1`, `2PF1`, `2V2L`, `2C2`, `2KW2`, `2PF2`, `2V3L`, `2C3`, `2KW3`, `2PF3`, `2V12`, `2V23`, `2V31`, `3V1L`, `3C1`, `3KW1`, `3PF1`, `3V2L`, `3C2`, `3KW2`, `3PF2`, `3V3L`, `3C3`, `3KW3`, `3PF3`, `3V12`, `3V23`, `3V31`, `4V1L`, `4C1`, `4KW1`, `4PF1`, `4V2L`, `4C2`, `4KW2`, `4PF2`, `4V3L`, `4C3`, `4KW3`, `4PF3`, `4V12`, `4V23`, `4V31`, `5V1L`, `5C1`, `5KW1`, `5PF1`, `5V2L`, `5C2`, `5KW2`, `5PF2`, `5V3L`, `5C3`, `5KW3`, `5PF3`, `5V12`, `5V23`, `5V31`, `6V1L`, `6C1`, `6KW1`, `6PF1`, `6V2L`, `6C2`, `6KW2`, `6PF2`, `6V3L`, `6C3`, `6KW3`, `6PF3`, `6V12`, `6V23`, `6V31`, `7V1L`, `7C1`, `7KW1`, `7PF1`, `7V2L`, `7C2`, `7KW2`, `7PF2`, `7V3L`, `7C3`, `7KW3`, `7PF3`, `7V12`, `7V23`, `7V31`, `8V1L`, `8C1`, `8KW1`, `8PF1`, `8V2L`, `8C2`, `8KW2`, `8PF2`, `8V3L`, `8C3`, `8KW3`, `8PF3`, `8V12`, `8V23`, `8V31`, `9V1L`, `9C1`, `9KW1`, `9PF1`, `9V2L`, `9C2`, `9KW2`, `9PF2`, `9V3L`, `9C3`, `9KW3`, `9PF3`, `9V12`, `9V23`, `9V31`) VALUES ("; // Modify `your_table` and add columns


            for (int d = 0; d < receive_size - 3 && num_extracted < NUM_VALUES; d += 4) {
                unsigned char temp_bytes[4];

                // Copy 4 bytes (ensure correct byte order)
                memcpy(temp_bytes, ucResponse + d, 4);

                // Convert to floating point value with correct endianness
                float value;
                memcpy(&value, temp_bytes, sizeof(float));

                // Convert endianness if necessary (assuming little-endian)
                value = ntohl(*(uint32_t *)&value);

                // Format as string
                char temp_str[20]; // Adjust size for floating-point formatting
                snprintf(temp_str, sizeof(temp_str), "%.6f", value);

                // Add to SQL string with comma separator
                if (num_extracted > 0) {
                    strcat(sql_string, ", ");
                }
                strcat(sql_string, "'");
                strcat(sql_string, temp_str);
                strcat(sql_string, "'");

                num_extracted++;
            }

            // Close SQL string and handle insertion
            strcat(sql_string, ")");
            printf("SQL string: %s\n", sql_string);

            qstate = mysql_query(cona, sql_string);
            if (qstate < 0) {
                fprintf(stderr, "mysql_query() failed: %s\n", mysql_error(cona));
                mysql_close(cona);
                return 1;
            }
            if (qstate == 0) {
                printf("Query sent to MySQL database!\n");
            }
        }
    }

    // Close MySQL connection
    mysql_close(cona);

    return 0;
}
