/*
2 arguments are needed to be passed
argv[1] = server ipaddress
argv[2] = port number

*/


#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>

int main(int argc, char* argv[])
{
	if(argc != 3)
	{
		perror("Invalid number of arguments!\n");
		exit(1);
	}
	
	int sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if(sockfd < 0)
	{
		perror("Unable to open socket!\n");
		goto sock_failure;
	}
	
	
	int portno = atoi(argv[2]);
	struct sockaddr_in serv_addr;
	struct hostent *server;
	server = gethostbyname(argv[1]);
	if(server == NULL)
	{
		perror("Error, no such host!");
		goto name_resolution_failure;
	}
	
	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);
	serv_addr.sin_port = htons(portno);
	if(connect(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0)
	{
		perror("Connection failed!\n");
		goto connection_failure;
	}
	
	char buffer[255];
	int n = 0;
	while(1)
	{
		memset(buffer, 0, sizeof(buffer));
		fgets(buffer, 255, stdin);
		n = write(sockfd, buffer, strlen(buffer));
		if(n < 0)
		{
			perror("Write failed!\n");
			goto write_failure;
		}
		memset(buffer, 0, sizeof(buffer));
		n = read(sockfd, buffer, 255);
		if(n < 0)
		{	
			perror("Read failed!\n");
			goto read_failure;
		}
		printf("Server : %s", buffer);
		int i = strncmp("Bye", buffer, 3);
		if(i == 0)
		{
			break;
		}
	}
	
	close(sockfd);
	return 0;

	read_failure:
	write_failure:
	connection_failure:
	name_resolution_failure:
	close(sockfd);
	sock_failure:
	exit(1);
	
	
	
	

}
