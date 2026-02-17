#include "utils.hpp"

using namespace std;

int main(int argc, char *argv[]) {
	if (argc != 4) {
		perror("[CLIENT] Usage: ./subscriber <client_id> <server_ip> <server_port>");
		exit(EXIT_FAILURE);
	}

	setvbuf(stdout, NULL, _IONBF, BUFSIZ);

	// Read client ID, server IP, and port from command-line arguments
	char *client_id = argv[1];
	char *server_ip = argv[2];
	int server_port = atoi(argv[3]);

	struct sockaddr_in server_addr;

	// Create and connect the TCP socket
	int socket_desc = create_tcp_client_socket(&server_addr, server_port, server_ip);

	if(connect(socket_desc, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0){
		perror("[CLIENT] Unable to connect\n");
		return -1;
	}

	// Send connection request to server
	send_stp_request(socket_desc, START_CONN, client_id, NULL);

	// Set up polling for STDIN and server socket
	struct pollfd pfds[2];
	int nfds = 0;

	pfds[nfds].fd = STDIN_FILENO;
	pfds[nfds].events = POLLIN;
	nfds++;

	pfds[nfds].fd = socket_desc;
	pfds[nfds].events = POLLIN;
	nfds++;

	while (true) {
		if (poll(pfds, nfds, -1) == -1) {
			perror("[CLIENT] Poll error.\n");
			break;
		}

		// Handle input from STDIN
		if (pfds[0].revents & POLLIN) {
			char command[STDIN_COMMAND_SIZE];

			fgets(command, sizeof(command), stdin);

			char *cmd, *topic;
			cmd = strtok(command, " \n");
			topic = strtok(NULL, " \n");

			if (strcmp(cmd, "subscribe") == 0) {
				printf("Subscribed to topic %s.\n", topic);
				send_stp_request(socket_desc, SUBSCRIBE, client_id, topic);
				continue;
			}

			if (strcmp(cmd, "unsubscribe") == 0) {
				printf("Unsubscribed from topic %s.\n", topic);
				send_stp_request(socket_desc, UNSUBSCRIBE, client_id, topic);
				continue;
			}

			if (strcmp(cmd, "exit") == 0) {
				send_stp_request(socket_desc, STOP_CONN, client_id, NULL);
				break;
			}

			if (strcmp(cmd, "") == 0) {
				continue;
			}

			perror("[CLIENT] Invalid command.\n");
		}

		// Handle message from server
		if (pfds[1].revents & POLLIN) {
			char buffer[STP_PACKET_SIZE];

			int bytes_received = recv_all(socket_desc, buffer, sizeof(buffer));
			if (bytes_received < 0) {
				perror("[CLIENT] Error while receiving STP packet.\n");
				break;
			}
			if (bytes_received == 0) {
				perror("[CLIENT] Connection closed.\n");
				break;
			}

			struct stp *stp_packet = (struct stp *)buffer;
			uint8_t type = stp_packet->subs.ttp_packet.payload_type;

			// Handle disconnection request
			if (stp_packet->flag == STP_REQUEST && stp_packet->req.type == STOP_CONN) {
				break;
			}

			// Parse and display the received payload
			switch (type) {
				case PAYLOAD_INT:
					parse_payload_int(stp_packet);
					break;
				case PAYLOAD_SHORT_REAL:
					parse_payload_short_real(stp_packet);
					break;
				case PAYLOAD_FLOAT:
					parse_payload_float(stp_packet);
					break;
				case PAYLOAD_STRING:
					parse_payload_string(stp_packet);
					break;
				default:
					perror("[CLIENT] Unknown payload type.\n");
					break;
			}
		}
	}

	close(socket_desc);

	return 0;
}
