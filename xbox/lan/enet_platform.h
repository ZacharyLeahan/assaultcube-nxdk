#pragma once
/* Provide ENet's platform types from the XODK POSIX socket API. */
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>
#define __ENET_UNIX_H__
#define __ENET_WIN32_H__
#define ENET_CALLBACK
#define ENET_API extern
#define ENET_SOCKET_NULL (-1)
#define ENET_HOST_TO_NET_16 htons
#define ENET_NET_TO_HOST_16 ntohs
#define ENET_HOST_TO_NET_32 htonl
#define ENET_NET_TO_HOST_32 ntohl
typedef int ENetSocket;
typedef fd_set ENetSocketSet;
typedef struct { void *data; size_t dataLength; } ENetBuffer;
