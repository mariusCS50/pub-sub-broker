#pragma once

#include <bits/stdc++.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <linux/if_packet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <asm/byteorder.h>
#include <arpa/inet.h>
#include <sys/poll.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <netinet/ip.h>

#define MAX_CLIENTS 1000

#define CLIENT_ID_SIZE 10
#define TOPIC_SIZE 50
#define DATA_SIZE 1500

#define STDIN_COMMAND_SIZE 100
#define TTP_PACKET_SIZE 1551
#define STP_PACKET_SIZE sizeof(struct stp)

#define STP_REQUEST 0
#define STP_SUBS 1

#define START_CONN 0
#define SUBSCRIBE 1
#define UNSUBSCRIBE 2
#define STOP_CONN 3

#define PAYLOAD_INT 0
#define PAYLOAD_SHORT_REAL 1
#define PAYLOAD_FLOAT 2
#define PAYLOAD_STRING 3

// Topic Transfer Protocol
struct ttp {
	uint8_t topic[TOPIC_SIZE];
	uint8_t payload_type;
	uint8_t payload[DATA_SIZE];
} __attribute__((packed));

// Request structure
struct request {
	uint8_t type;
	uint8_t client_id[CLIENT_ID_SIZE];
	uint8_t topic[TOPIC_SIZE];
} __attribute__((packed));

// Subscription structure
struct subscription {
	struct in_addr sender_ip;
	in_port_t sender_port;
	struct ttp ttp_packet;
} __attribute__((packed));

// Subscription Transfer Protocol
struct stp {
	uint8_t flag;
	union {
		struct subscription subs;
		struct request req;
	};
} __attribute__((packed));