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
	char temp_buffer[64];
	sprintf(temp_buffer, "%d %d %d\n", root->ID, root->left_stock, root->price);
	strcat(msg_buffer, temp_buffer);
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
	fprintf(fp, "%d %d %d\n", root->ID, root->left_stock, root->price);
	save_tree(fp, root->right);
}

void delete_tree(node* root) {
	if (root == NULL) return;
	delete_tree(root->left);
	delete_tree(root->right);
	free(root);
}
/******************** End: Binary search tree functions ********************/

/************************** Start: Pool functions **************************/
typedef struct _pool {
	int max_fd;
	fd_set read_set;
	fd_set ready_set;
	int n_ready;
	int max_index;
	int client_fd[FD_SETSIZE];
	rio_t client_rio[FD_SETSIZE];
} pool;

void init_pool(int listenfd, pool* p) {
	p->max_index = -1;
	for (int i = 0; i < FD_SETSIZE; i++)
		p->client_fd[i] = -1;
	p->max_fd = listenfd;
	FD_ZERO(&p->read_set);
	FD_SET(listenfd, &p->read_set);
}

void add_client(int connfd, pool* p) {
	p->n_ready--;
	for (int i = 0; i < FD_SETSIZE; i++) {
		if (p->client_fd[i] < 0) {
			p->client_fd[i] = connfd;
			Rio_readinitb(&p->client_rio[i], connfd);
			FD_SET(connfd, &p->read_set);
			p->max_fd = connfd > p->max_fd ? connfd : p->max_fd;
			p->max_index = i > p->max_index ? i : p->max_index;
			return;
		}
	}
	app_error("add_client error: Too many clients\n");
}

void check_clients(pool* p) {
	int connfd, n;
	char buffer[MAXLINE];
	for (int i = 0; i <= p->max_index && p->n_ready > 0; i++) {
		connfd = p->client_fd[i];
		if (connfd > 0 && FD_ISSET(connfd, &p->ready_set)) {
			p->n_ready--;
			while ((n = Rio_readlineb(&p->client_rio[i], buffer, MAXLINE)) != 0) {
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
					else if (target->left_stock < amount)
						sprintf(msg_buffer, "Not enough left stock\n");
					else {
						target->left_stock -= amount;
						sprintf(msg_buffer, "[buy] " ANSI_COLOR_GREEN "success" ANSI_COLOR_RESET "\n");
					}
					strcat(msg_buffer, "\n");
					Rio_writen(connfd, msg_buffer, strlen(msg_buffer));
				}
				else if (!strcmp(command, "sell")) {
					node* target = search_tree(root, stock_ID);
					if (target == NULL)
						sprintf(msg_buffer, "Invalid stock ID\n");
					else {
						target->left_stock += amount;
						sprintf(msg_buffer, "[sell] " ANSI_COLOR_GREEN "success" ANSI_COLOR_RESET "\n");
					}
					strcat(msg_buffer, "\n");
					Rio_writen(connfd, msg_buffer, strlen(msg_buffer));
				}
				else if (!strcmp(command, "exit")) {
					Close(connfd);
					FD_CLR(connfd, &p->read_set);
					p->client_fd[i] = -1;
				}
				else {
					char* err_msg = "Unknown command\n\n";
					Rio_writen(connfd, err_msg, strlen(err_msg));
				}
				if (p->client_rio[i].rio_cnt <= 0) break;
			}
			/* Handle EOF */
			if (n == 0) {
				Close(connfd);
				FD_CLR(connfd, &p->read_set);
				p->client_fd[i] = -1;
			}
		}
	}
}
/*************************** End: Pool functions ***************************/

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
	int listenfd, connfd;
	socklen_t clientlen;
	struct sockaddr_storage clientaddr;
	char client_hostname[MAXLINE], client_port[MAXLINE];
	static pool pool;
	if (argc != 2) {
		fprintf(stderr, "usage: %s <port>\n", argv[0]);
		exit(0);
	}
	Signal(SIGINT, sigint_handler);
	create_tree();
	listenfd = Open_listenfd(argv[1]);
	init_pool(listenfd, &pool);
	while (1) {
		pool.ready_set = pool.read_set;
		pool.n_ready = Select(pool.max_fd + 1, &pool.ready_set, NULL, NULL, NULL);
		if (FD_ISSET(listenfd, &pool.ready_set)) {
			clientlen = sizeof(struct sockaddr_storage);
			connfd = Accept(listenfd, (SA*)&clientaddr, &clientlen);
			Getnameinfo((SA*)&clientaddr, clientlen, client_hostname, MAXLINE, client_port, MAXLINE, 0);
			printf(ANSI_COLOR_GREEN "Connected " ANSI_COLOR_RESET "to: (%s, %s)\n", client_hostname, client_port);
			add_client(connfd, &pool);
		}
		check_clients(&pool);
	}
	exit(0);
}