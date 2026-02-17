#include "utils.hpp"

using namespace std;

// Function to add a new file descriptor to the pollfd array
void add_pollfd(struct pollfd* &pfds, int &nfds, int new_fd) {
    for (int i = 0; i < nfds; ++i) {
        if (pfds[i].fd == -1) {
            pfds[i].fd = new_fd;
            pfds[i].events = POLLIN;
            return;
        }
    }

    // If no empty slot, increase array size
    pfds = (struct pollfd *)realloc(pfds, (nfds + 1) * sizeof(struct pollfd));
    pfds[nfds].fd = new_fd;
    pfds[nfds].events = POLLIN;
    nfds++;
}

int main(int argc, char *argv[]) {
	if (argc != 2) {
		perror("[SERV] Usage: ./server <port>");
		exit(EXIT_FAILURE);
	}

	setvbuf(stdout, NULL, _IONBF, BUFSIZ);

	// Maps to store subscriptions and client connections
	unordered_map<string, set<string>> subscriptions;
	unordered_map<string, int> client_fds;
	set<string> clients;

	struct sockaddr_in client_addr;
	socklen_t addr_len = sizeof(client_addr);

	int port = atoi(argv[1]);

	// Create UDP and TCP sockets
	int udp_socket = create_udp_server_socket(port);
	int tcp_socket = create_tcp_server_socket(port);

	// Pollfd array to track fds
	struct pollfd *pfds = (struct pollfd *)malloc(3 * sizeof(struct pollfd));
	int nfds = 0;

	// Add STDIN to poll (to check for "exit" command)
	pfds[nfds].fd = STDIN_FILENO;
	pfds[nfds].events = POLLIN;
	pfds[nfds].revents = 0;
	nfds++;

	// Add UDP socket to poll
	pfds[nfds].fd = udp_socket;
	pfds[nfds].events = POLLIN;
	pfds[nfds].revents = 0;
	nfds++;

	// Add TCP socket to poll
	pfds[nfds].fd = tcp_socket;
	pfds[nfds].events = POLLIN;
	pfds[nfds].revents = 0;
	nfds++;

	char udp_buff[TTP_PACKET_SIZE], tcp_buff[STP_PACKET_SIZE];

	while (true) {
		if (poll(pfds, nfds, -1) == -1) {
			perror("[SERV] Poll error");
			break;
		}

		// Handle input from STDIN
		if (pfds[0].revents & POLLIN) {
			char command[STDIN_COMMAND_SIZE];

			fgets(command, sizeof(command), stdin);
			if (strcmp(command, "exit\n") == 0) {
				break;
			} else {
				perror("[SERV] Invalid command");
			}
		}

		for (int i = 1; i < nfds; i++) {
		   	if ((pfds[i].revents & POLLIN) == 0) {
				continue;
			}

			// Handle new TCP connection request
			if (pfds[i].fd == tcp_socket) {
				int client_socket = accept(tcp_socket, (struct sockaddr*)&client_addr, &addr_len);
				if (client_socket < 0) {
					perror("[SERV] Error while accepting connection");
					continue;
				};

				// Disable Nagle’s algorithm
				int enable = 1;
				if (setsockopt(client_socket, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(enable)) < 0) {
					perror("[CLIENT] Error while setting TCP_NODELAY");
					exit(EXIT_FAILURE);
				}

				// Receive connection request from client
				ssize_t bytes_received = recv_all(client_socket, tcp_buff, sizeof(tcp_buff));
				if (bytes_received < 0) {
					perror("[SERV] Error while receiving TCP packet");
					continue;
				}
				if (bytes_received == 0) {
					perror("[SERV] TCP connection closed");
					close(client_socket);
					continue;
				}

				struct stp *stp_packet = (struct stp *)tcp_buff;
				string client_id((char *)stp_packet->req.client_id);

				// If client already connected, reject it
				if (clients.find(client_id) != clients.end()) {
					printf("Client %s already connected.\n", client_id.c_str());
					send_stp_request(client_socket, STOP_CONN, (char *)client_id.c_str(), NULL);
					close(client_socket);
					continue;
				}

				// Accept and register the new client
				printf("New client %s connected from %s:%d.\n",
					   client_id.c_str(), inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

				clients.insert(client_id);
				client_fds[client_id] = client_socket;
				add_pollfd(pfds, nfds, client_socket);

			} else if (pfds[i].fd == udp_socket) {
				// Handle UDP message
				ssize_t bytes_received = recvfrom(udp_socket, udp_buff, sizeof(udp_buff), 0,
												  (struct sockaddr*)&client_addr, &addr_len);
				if (bytes_received < 0) {
					perror("[SERV] Error while receiving UDP packet");
					continue;
				}
				if (bytes_received == 0) {
					perror("[SERV] UDP connection closed");
					continue;
				}

				// Prepare STP message with UDP content
				struct ttp *ttp_packet = (struct ttp *)udp_buff;

				struct stp stp_packet = {
					.flag = STP_SUBS,
					.subs = {
						.sender_ip = client_addr.sin_addr,
						.sender_port = client_addr.sin_port,
						.ttp_packet = *ttp_packet
					}
				};

				string topic((char *)ttp_packet->topic);
				set<string> sent_clients;

				// Send message to all subscribed clients
				for (auto [subscription, clients] : subscriptions) {
					if (!match_topic(topic, subscription)) {
						continue;
					}
					for (string client : clients) {
						if (sent_clients.count(client) == 0 && client_fds.count(client) > 0) {
							send_all(client_fds[client], &stp_packet, sizeof(stp_packet));
							sent_clients.insert(client);
						}
					}
				}
			} else {
				// Handle client TCP request
				int bytes_received = recv_all(pfds[i].fd, tcp_buff, sizeof(tcp_buff));
				if (bytes_received < 0) {
					perror("[SERV] Error while receiving TCP packet\n");
					continue;
				}
				if (bytes_received == 0) {
					perror("[SERV] Connection closed");
					close(pfds[i].fd);
					continue;
				}

				struct stp *stp_packet = (struct stp *)tcp_buff;

				if (stp_packet->flag != STP_REQUEST) {
					perror("[SERV] Invalid STP flag, expected STP_REQUEST");
					continue;
				}

				string client_id((char *)stp_packet->req.client_id);
				string topic((char *)stp_packet->req.topic);

				if (stp_packet->req.type == SUBSCRIBE) {
					subscriptions[topic].insert(client_id);
					continue;
				}

				if (stp_packet->req.type == UNSUBSCRIBE) {
					subscriptions[topic].erase(client_id);
					continue;
				}

				if (stp_packet->req.type == STOP_CONN) {
					printf("Client %s disconnected.\n", client_id.c_str());

					clients.erase(client_id);
					client_fds.erase(client_id);

					close(pfds[i].fd);
					pfds[i].fd = -1;
					continue;
				}

				perror("[SERV] Invalid STP request type");
			}
		}
	}

	// Notify and close all client connections
	for (auto [client_id, client_fd] : client_fds) {
		send_stp_request(client_fd, STOP_CONN, (char *)client_id.c_str(), NULL);
		close(client_fd);
	}

	free(pfds);

	close(udp_socket);
	close(tcp_socket);

	return 0;
}
