#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char* argv[])
{
	if(argc != 2)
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
	
	int portno = atoi(argv[1]);
	struct sockaddr_in serv_addr;
	
	memset(&serv_addr, 0, sizeof(serv_addr));
	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(portno);
	serv_addr.sin_addr.s_addr = INADDR_ANY; // instead of this you can give the exact ip addr
	
	if(bind(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0)
	{
		perror("Binding failed!\n");
		goto bind_failure;
	}
	
	listen(sockfd, 5); //maximum no. of clients = 5
	
	struct sockaddr_in cli_addr;
	memset(&cli_addr, 0, sizeof(cli_addr));
	socklen_t clilen;
	clilen = sizeof(cli_addr);
	
	int newsockfd = accept(sockfd, (struct sockaddr*)&cli_addr, &clilen);
	if(newsockfd < 0)
	{
		perror("Accept failed!\n");
		goto accept_failure;
	}
	
	char buffer[32];
	int n = 0;
	int num1, num2, operator;
	
	while(1)
	{
		n = write(newsockfd, "Enter first number ", sizeof("Enter first number "));
		if(n < 0)
		{
			perror("Write failed!\n");
			goto write_failure;
		}
		n = read(newsockfd, num1, sizeof(int));
		if(n < 0)
		{
			perror("Read failed!\n");
			goto read_failure;
		}
		
		printf("Client : %s\n" , buffer);
		
		memset(buffer, 0, sizeof(buffer));
		fgets(buffer, 255, stdin);
		n = write(newsockfd, buffer, strlen(buffer));
		if(n < 0)
		{
			perror("Write failed!\n");
			goto write_failure;
		}
		int i = strncmp("Bye", buffer, 3);
		if(i == 0)
		{
			break;
		}
		
	}
	close(newsockfd);
	close(sockfd);
	return 0;
	
	write_failure:
	read_failure:
	close(newsockfd);
	accept_failure:
	bind_failure:
	close(sockfd);
	sock_failure:
	exit(1);
	
	
	
	

}
