#include "csapp.h"

#define ANSI_COLOR_GREEN "\033[0;32m"
#define ANSI_COLOR_RESET "\033[0m"

void echo(int connfd);

/******************* Start: Binary search tree functions *******************/
typedef struct _node {
	int ID;
	int left_stock;
	int price;
	struct _node* left;
	struct _node* right;
	sem_t mutex;
} node;
node* root = NULL;

node* insert_tree(node* root, int ID, int left_stock, int price) {
	if (root == NULL) {
		node* new_node = (node*)Malloc(sizeof(node));
		new_node->ID = ID;
		new_node->left_stock = left_stock;
		new_node->price = price;
		new_node->left = NULL;
		new_node->right = NULL;
		sem_init(&new_node->mutex, 0, 1);
		return new_node;
	}
	if (ID < root->ID) root->left = insert_tree(root->left, ID, left_stock, price);
	else root->right = insert_tree(root->right, ID, left_stock, price);
	return root;
}

void create_tree(void) {
	FILE* fp = fopen("stock.txt", "r");
	if (fp == NULL) {
		app_error("stock.txt open failed\n");
		exit(0);
	}
	int ID, left_stock, price;
	while (fscanf(fp, "%d %d %d", &ID, &left_stock, &price) != EOF)
		root = insert_tree(root, ID, left_stock, price);
	fclose(fp);
}

void traverse_tree(node* root, char* msg_buffer) {
	if (root == NULL) return;
	traverse_tree(root->left, msg_buffer);
	P(&root->mutex);
	char temp_buffer[32];
	sprintf(temp_buffer, "%d %d %d\n", root->ID, root->left_stock, root->price);
	strcat(msg_buffer, temp_buffer);
	V(&root->mutex);
	traverse_tree(root->right, msg_buffer);
}

node* search_tree(node* root, int targetID) {
	if (root == NULL) return NULL;
	if (targetID < root->ID)
		return search_tree(root->left, targetID);
	else if (targetID > root->ID)
		return search_tree(root->right, targetID);
	else
		return root;
}

void save_tree(FILE* fp, node* root) {
	if (root == NULL) return;
	save_tree(fp, root->left);
	P(&root->mutex);
	fprintf(fp, "%d %d %d\n", root->ID, root->left_stock, root->price);
	V(&root->mutex);
	save_tree(fp, root->right);
}

void delete_tree(node* root) {
	if (root == NULL) return;
	delete_tree(root->left);
	delete_tree(root->right);
	free(root);
}
/******************** End: Binary search tree functions ********************/

void* thread_routine(void* vargp) {
	int connfd = *((int*)vargp);
	Pthread_detach(pthread_self());
	Free(vargp);
	char buffer[MAXLINE];
	int n;
	rio_t rio;
	Rio_readinitb(&rio, connfd);
	while ((n = Rio_readlineb(&rio, buffer, MAXLINE)) != 0) {
		printf("Server received %d bytes\n", n);
		char command[MAXLINE] = "", msg_buffer[MAXLINE] = "";
		int stock_ID, amount;
		sscanf(buffer, "%s %d %d", command, &stock_ID, &amount);
		if (!strcmp(command, "show")) {
			traverse_tree(root, msg_buffer);
			strcat(msg_buffer, "\n");
			Rio_writen(connfd, msg_buffer, strlen(msg_buffer));
		}
		else if (!strcmp(command, "buy")) {
			node* target = search_tree(root, stock_ID);
			if (target == NULL)
				sprintf(msg_buffer, "Invalid stock ID\n");
			else {
				P(&target->mutex);
				if (target->left_stock < amount)
					sprintf(msg_buffer, "Not enough left stock\n");
				else {
					target->left_stock -= amount;
					sprintf(msg_buffer, "[buy] " ANSI_COLOR_GREEN "success" ANSI_COLOR_RESET "\n");
				}
				V(&target->mutex);
			}
			strcat(msg_buffer, "\n");
			Rio_writen(connfd, msg_buffer, strlen(msg_buffer));
		}
		else if (!strcmp(command, "sell")) {
			node* target = search_tree(root, stock_ID);
			if (target == NULL)
				sprintf(msg_buffer, "Invalid stock ID\n");
			else {
				P(&target->mutex);
				target->left_stock += amount;
				sprintf(msg_buffer, "[sell] " ANSI_COLOR_GREEN "success" ANSI_COLOR_RESET "\n");
				V(&target->mutex);
			}
			strcat(msg_buffer, "\n");
			Rio_writen(connfd, msg_buffer, strlen(msg_buffer));
		}
		else if (!strcmp(command, "exit")) {
			Close(connfd);
			return NULL;
		}
		else {
			char* err_msg = "Unknown command\n\n";
			Rio_writen(connfd, err_msg, strlen(err_msg));
		}
	}
	Close(connfd);
	return NULL;
}

void sigint_handler(int sig) {
	FILE* fp = fopen("stock.txt", "w");
	if (fp == NULL) {
		app_error("stock.txt open failed\n");
		exit(0);
	}
	save_tree(fp, root);
	fclose(fp);
	delete_tree(root);
	exit(0);
}

int main(int argc, char** argv) {
	int listenfd, *connfdp;
	socklen_t clientlen;
	struct sockaddr_storage clientaddr;
	char client_hostname[MAXLINE], client_port[MAXLINE];
	pthread_t tid;
	if (argc != 2) {
		fprintf(stderr, "usage: %s <port>\n", argv[0]);
		exit(0);
	}
	Signal(SIGINT, sigint_handler);
	create_tree();
	listenfd = Open_listenfd(argv[1]);
	while (1) {
		clientlen = sizeof(struct sockaddr_storage);
		connfdp = (int*)Malloc(sizeof(int));
		*connfdp = Accept(listenfd, (SA*)&clientaddr, &clientlen);
		Getnameinfo((SA*)&clientaddr, clientlen, client_hostname, MAXLINE, client_port, MAXLINE, 0);
		printf(ANSI_COLOR_GREEN "Connected " ANSI_COLOR_RESET "to (%s, %s)\n", client_hostname, client_port);
		Pthread_create(&tid, NULL, thread_routine, connfdp);
	}
	exit(0);
}
