#ifdef _WIN32
/* GetComputerNameExA (sysinfoapi.h) and inet_pton (ws2tcpip.h) are declared
 * only when the target Windows version is at least this new. */
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#endif

#include "sdl3_net.h"

#include "sdl3.h"

#include "errors.h"
#include "globvrpb.h"
#include "network.h"

#include <SDL3/SDL.h>

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SDL_PLATFORM_WINDOWS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET tSocket;
typedef int tSocket_length;
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int tSocket;
typedef socklen_t tSocket_length;
#define INVALID_SOCKET -1
#define closesocket close
#endif

/*
 * The original talks IPX, which no current system has. This is the same protocol over UDP.
 *
 * The game keeps 14 bytes for the address of a player and sends them to the other players, so they have one
 * layout on every system: 2, 0, port (big endian), IPv4 address, zeros.
 *
 * NETWORK.INI next to the game can change the defaults:
 *
 *   [Network]
 *   Port=12286           the first of the ports where a host waits for players
 *   Address=0.0.0.0      the address of this computer to use
 *   Broadcast=192.168.1.255   where to look for games, normally in every network of this computer
 *   Network0=10.0.0.5    more addresses to ask for games, up to Network15
 */

#define BROADCAST_HEADER "CAR2MSG"
#define JOINABLE_GAMES_CAPACITY 16
#define ADDRESS_SIZE 14
#define MAX_NETWORKS 32
#define COUNT_NETWORK_SETTINGS 16
#define MAX_MESSAGE_SIZE 512
/* The IPX socket of the original */
#define DEFAULT_PORT 0x2ffe
/* Games on one computer take one port each */
#define COUNT_PORTS 4

typedef struct {
    char bytes[ADDRESS_SIZE];
} tAddress;

tAddress gLocal_address;
tAddress gListen_address;
tAddress gLast_received_addr;
tAddress gNetworks[MAX_NETWORKS];
int gNumber_of_networks;
int gMsg_header_strlen;
tSocket gSocket = INVALID_SOCKET;
char gSend_buffer[MAX_MESSAGE_SIZE];
char gReceive_buffer[MAX_MESSAGE_SIZE + 1];
int gNumber_of_hosts;
tPD_net_game_info* gJoinable_games;
/* The hosts of these games. A host can answer from more than one address. */
static tPlayer_ID gHost_ids[JOINABLE_GAMES_CAPACITY];
static tPlayer_ID gPlayer_id;

static int GetLastSocketError(void) {
#ifdef SDL_PLATFORM_WINDOWS
    return WSAGetLastError();
#else
    return errno;
#endif
}

static bool WouldBlock(int pError) {
#ifdef SDL_PLATFORM_WINDOWS
    return pError == WSAEWOULDBLOCK;
#else
    return pError == EWOULDBLOCK || pError == EAGAIN;
#endif
}

static bool SetNonBlocking(tSocket pSocket) {
#ifdef SDL_PLATFORM_WINDOWS
    u_long on = 1;
    DWORD returned;
    BOOL report_unreachable = FALSE;

    /* A player who is gone must not make the next receive fail (SIO_UDP_CONNRESET) */
    WSAIoctl(pSocket, _WSAIOW(IOC_VENDOR, 12), &report_unreachable, sizeof(report_unreachable), NULL, 0, &returned, NULL, NULL);
    return ioctlsocket(pSocket, FIONBIO, &on) == 0;
#else
    return fcntl(pSocket, F_SETFL, fcntl(pSocket, F_GETFL) | O_NONBLOCK) != -1;
#endif
}

static void PackAddress(tAddress* pAddress, const struct sockaddr_in* pSock_addr) {
    memset(pAddress, 0, sizeof(*pAddress));
    pAddress->bytes[0] = 2;
    memcpy(&pAddress->bytes[2], &pSock_addr->sin_port, 2);
    memcpy(&pAddress->bytes[4], &pSock_addr->sin_addr, 4);
}

static void UnpackAddress(struct sockaddr_in* pSock_addr, const void* pAddress) {
    memset(pSock_addr, 0, sizeof(*pSock_addr));
    pSock_addr->sin_family = AF_INET;
    memcpy(&pSock_addr->sin_port, (const char*)pAddress + 2, 2);
    memcpy(&pSock_addr->sin_addr, (const char*)pAddress + 4, 4);
}

static bool SameAddress(const void* pAddress_1, const void* pAddress_2) {
    return memcmp((const char*)pAddress_1 + 2, (const char*)pAddress_2 + 2, 6) == 0;
}

static void AddressToString(char* pString, const void* pAddress) {
    const unsigned char* bytes = pAddress;

    sprintf(pString, "%d.%d.%d.%d:%d", bytes[4], bytes[5], bytes[6], bytes[7], bytes[2] << 8 | bytes[3]);
}

static bool SendBytes(const void* pData, int pSize, const void* pAddress, int pPort_offset) {
    struct sockaddr_in to;

    UnpackAddress(&to, pAddress);
    to.sin_port = htons((Uint16)(ntohs(to.sin_port) + pPort_offset));
    return sendto(gSocket, pData, pSize, 0, (const struct sockaddr*)&to, sizeof(to)) >= 0;
}

/* Returns the size of the message, -1 if there is none */
static int ReceiveBytes(void* pBuffer, int pSize, tAddress* pAddress) {
    struct sockaddr_in from;
    tSocket_length from_length;
    int size;

    from_length = sizeof(from);
    size = (int)recvfrom(gSocket, pBuffer, pSize, 0, (struct sockaddr*)&from, &from_length);
    if (size >= 0) {
        PackAddress(pAddress, &from);
    }
    return size;
}

static bool ReadSetting(const char* pName, char* pValue, size_t pSize) {
    char path[sizeof(gPathNetworkIni) + 16];
    char line[256];
    char* value;
    char* end;
    bool in_section;
    bool found;
    FILE* f;

    SDL_snprintf(path, sizeof(path), "%s/NETWORK.INI", gPathNetworkIni);
    f = fopen(path, "rt");
    if (f == NULL) {
        return false;
    }
    in_section = false;
    found = false;
    while (!found && fgets(line, sizeof(line), f) != NULL) {
        if (line[0] == '[') {
            in_section = SDL_strncasecmp(line, "[Network]", 9) == 0;
            continue;
        }
        value = strchr(line, '=');
        if (!in_section || value == NULL) {
            continue;
        }
        *value++ = '\0';
        for (end = line + strlen(line); end > line && SDL_isspace((unsigned char)end[-1]); end--) {
        }
        *end = '\0';
        if (SDL_strcasecmp(line, pName) != 0) {
            continue;
        }
        while (SDL_isspace((unsigned char)*value)) {
            value++;
        }
        value[strcspn(value, " \t\r\n;")] = '\0';
        SDL_strlcpy(pValue, value, pSize);
        found = value[0] != '\0';
    }
    fclose(f);
    return found;
}

static bool ReadAddressSetting(const char* pName, struct in_addr* pAddress) {
    char s[64];

    return ReadSetting(pName, s, sizeof(s)) && inet_pton(AF_INET, s, pAddress) == 1;
}

static void AddNetwork(Uint32 pAddress, int pPort) {
    struct sockaddr_in network;
    char s[32];

    if (gNumber_of_networks >= MAX_NETWORKS) {
        return;
    }
    memset(&network, 0, sizeof(network));
    network.sin_family = AF_INET;
    network.sin_port = htons((Uint16)pPort);
    network.sin_addr.s_addr = pAddress;
    PackAddress(&gNetworks[gNumber_of_networks], &network);
    AddressToString(s, &gNetworks[gNumber_of_networks]);
    dr_dprintf("Games are looked for at '%s'", s);
    gNumber_of_networks++;
}

/* A message to 255.255.255.255 leaves by one network card only, and that can be the one of a virtual machine */
static void AddLocalNetworks(int pPort) {
#ifdef SDL_PLATFORM_WINDOWS
    INTERFACE_INFO interfaces[32];
    DWORD size;
    DWORD i;

    if (WSAIoctl(gSocket, SIO_GET_INTERFACE_LIST, NULL, 0, interfaces, sizeof(interfaces), &size, NULL, NULL) != 0) {
        return;
    }
    for (i = 0; i < size / sizeof(interfaces[0]); i++) {
        u_long flags = interfaces[i].iiFlags;

        if ((flags & IFF_UP) && (flags & IFF_BROADCAST) && !(flags & IFF_LOOPBACK)) {
            AddNetwork(interfaces[i].iiAddress.AddressIn.sin_addr.s_addr
                | ~interfaces[i].iiNetmask.AddressIn.sin_addr.s_addr, pPort);
        }
    }
#else
    struct ifaddrs* interfaces;
    const struct ifaddrs* p;

    if (getifaddrs(&interfaces) != 0) {
        return;
    }
    for (p = interfaces; p != NULL; p = p->ifa_next) {
        if ((p->ifa_flags & IFF_UP) && (p->ifa_flags & IFF_BROADCAST) && !(p->ifa_flags & IFF_LOOPBACK)
                && p->ifa_addr != NULL && p->ifa_addr->sa_family == AF_INET && p->ifa_netmask != NULL) {
            AddNetwork(((const struct sockaddr_in*)p->ifa_addr)->sin_addr.s_addr
                | ~((const struct sockaddr_in*)p->ifa_netmask)->sin_addr.s_addr, pPort);
        }
    }
    freeifaddrs(interfaces);
#endif
}

/* Finds the address of this computer that is used to send to another one. This sends nothing. */
static bool FindAddressOnTheWayTo(struct in_addr* pLocal, const struct sockaddr_in* pTo) {
    struct sockaddr_in name;
    tSocket_length name_length;
    tSocket s;
    int broadcast;
    bool found;

    s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        return false;
    }
    broadcast = 1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&broadcast, sizeof(broadcast));
    name_length = sizeof(name);
    found = connect(s, (const struct sockaddr*)pTo, sizeof(*pTo)) == 0
        && getsockname(s, (struct sockaddr*)&name, &name_length) == 0;
    if (found) {
        *pLocal = name.sin_addr;
    }
    closesocket(s);
    return found;
}

/* The address that a host tells the players. It is a guess when there is more than one network. */
static void FindLocalAddress(struct sockaddr_in* pLocal) {
    struct sockaddr_in to;

    if (pLocal->sin_addr.s_addr != htonl(INADDR_ANY)) {
        return;
    }
    UnpackAddress(&to, &gNetworks[0]);
    if (to.sin_addr.s_addr == htonl(INADDR_BROADCAST)) {
        struct sockaddr_in outside = to;

        /* An address that is kept free for documentation: this finds the network with the way to the internet */
        inet_pton(AF_INET, "192.0.2.1", &outside.sin_addr);
        if (FindAddressOnTheWayTo(&pLocal->sin_addr, &outside)) {
            return;
        }
    }
    if (!FindAddressOnTheWayTo(&pLocal->sin_addr, &to)) {
        pLocal->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }
}

void C2_HOOK_FASTCALL PDNetObtainSystemUserName(char* pName, int pMax_length) {
    char* p;

#ifdef SDL_PLATFORM_WINDOWS
    char buffer[64];
    DWORD size;

    size = SDL_arraysize(buffer);
    if (GetComputerNameExA(ComputerNameDnsHostname, buffer, &size)) {
        SDL_strlcpy(pName, buffer, pMax_length);
    } else {
        SDL_strlcpy(pName, "unknown", pMax_length);
    }
#else
    if (gethostname(pName, pMax_length) != 0) {
        SDL_strlcpy(pName, "unknown", pMax_length);
    }
    pName[pMax_length - 1] = '\0';
#endif
    while ((p = strpbrk(pName, "_=(){}[]<>!$%^&*/:@~;'#,?\\|`\"")) != NULL) {
        *p = '-';
    }
}

int C2_HOOK_FASTCALL PDNetInitialise(void) {
    struct sockaddr_in local;
    struct in_addr network;
    tSocket_length local_length;
    char s[32];
    int broadcast;
    bool everywhere;
    int port;
    int i;

    dr_dprintf("PDNetInitialise()");
#ifdef SDL_PLATFORM_WINDOWS
    {
        WSADATA data;

        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            dr_dprintf("PDNetInitialise(): WSAStartup() failed");
            return -1;
        }
    }
#endif
    gSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (gSocket == INVALID_SOCKET) {
        dr_dprintf("PDNetInitialise(): Failed to create socket - error %d", GetLastSocketError());
        return -1;
    }
    broadcast = 1;
    setsockopt(gSocket, SOL_SOCKET, SO_BROADCAST, (const char*)&broadcast, sizeof(broadcast));
    if (!SetNonBlocking(gSocket)) {
        dr_dprintf("PDNetInitialise(): Cannot switch to non-blocking mode - error %d", GetLastSocketError());
        PDNetShutdown();
        return -1;
    }

    port = DEFAULT_PORT;
    if (ReadSetting("Port", s, sizeof(s))) {
        port = SDL_atoi(s);
    }
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    ReadAddressSetting("Address", &local.sin_addr);
    for (i = 0; i <= COUNT_PORTS; i++) {
        /* With any other port it can still join a game */
        local.sin_port = i < COUNT_PORTS ? htons((Uint16)(port + i)) : 0;
        if (bind(gSocket, (const struct sockaddr*)&local, sizeof(local)) == 0) {
            break;
        }
    }
    if (i > COUNT_PORTS) {
        dr_dprintf("PDNetInitialise(): Error on bind() - error %d", GetLastSocketError());
        PDNetShutdown();
        return -1;
    }
    local_length = sizeof(local);
    getsockname(gSocket, (struct sockaddr*)&local, &local_length);

    gNumber_of_networks = 0;
    everywhere = !ReadAddressSetting("Broadcast", &network);
    AddNetwork(everywhere ? htonl(INADDR_BROADCAST) : network.s_addr, port);
    for (i = 0; i < COUNT_NETWORK_SETTINGS; i++) {
        sprintf(s, "Network%d", i);
        if (ReadAddressSetting(s, &network)) {
            AddNetwork(network.s_addr, port);
        }
    }
    if (everywhere && local.sin_addr.s_addr == htonl(INADDR_ANY)) {
        AddLocalNetworks(port);
    }

    FindLocalAddress(&local);
    PackAddress(&gLocal_address, &local);
    AddressToString(s, &gLocal_address);
    dr_dprintf("Socket bound OK; local address is '%s'", s);

    gPlayer_id = SDL_rand_bits();
    gMsg_header_strlen = (int)strlen(BROADCAST_HEADER);
    return 0;
}

int C2_HOOK_FASTCALL PDNetShutdown(void) {

    dr_dprintf("PDNetShutdown()");
    if (gSocket != INVALID_SOCKET) {
        closesocket(gSocket);
#ifdef SDL_PLATFORM_WINDOWS
        WSACleanup();
#endif
    }
    gSocket = INVALID_SOCKET;
    return 0;
}

int C2_HOOK_FASTCALL PDNetJoinGame(tNet_game_details* pGame_details, const char* pName) {
    dr_dprintf("PDNetJoinGame()");
    return 0;
}

void C2_HOOK_FASTCALL PDNetHostFinishGame(void) {

    dr_dprintf("PDNetHostFinishGame()");
}

void C2_HOOK_FASTCALL PDNetLeaveGame(void) {

    dr_dprintf("PDNetLeaveGame()");
}

/* The original takes the number of a game and of a player from the address of the network card. */
tU32 C2_HOOK_FASTCALL PDNetExtractGameID(tNet_game_details* pDetails) {
    const unsigned char* bytes = (const unsigned char*)pDetails->pd_net_info.addr;

    return (tU32)(bytes[4] << 24 | bytes[5] << 16 | bytes[6] << 8 | bytes[7]) ^ (tU32)(bytes[2] << 24 | bytes[3] << 16);
}

tPlayer_ID C2_HOOK_FASTCALL PDNetExtractPlayerID(tNet_game_details* pDetails) {

    (void)pDetails;
    return gPlayer_id;
}

/* The number of the player at the end tells our own messages from others: they come back to a broadcaster. */
void MakeMessageToSend(int pMessage_type) {
    sprintf(gSend_buffer, "XXXX%s%.1d%8.8x", BROADCAST_HEADER, pMessage_type, (unsigned)gPlayer_id);
}

static tPlayer_ID GetSenderOfMessage(const char* pMessage_str, int pSize) {
    char id[9];

    if (pSize < 4 + gMsg_header_strlen + 1 + 8) {
        return 0;
    }
    SDL_strlcpy(id, &pMessage_str[4 + gMsg_header_strlen + 1], sizeof(id));
    return (tPlayer_ID)strtoul(id, NULL, 16);
}

static bool IsOurOwnMessage(const char* pMessage_str, int pSize) {

    return GetSenderOfMessage(pMessage_str, pSize) == gPlayer_id;
}

int GetMessageTypeFromMessage(const char* pMessage_str, int pSize) {
    const char* real_msg;
    int msg_type_int;

    if (pSize > 4 + gMsg_header_strlen) {
        real_msg = &pMessage_str[4];
        if (memcmp(real_msg, BROADCAST_HEADER, gMsg_header_strlen) == 0) {
            msg_type_int = real_msg[gMsg_header_strlen] - '0';
            if (msg_type_int == 1 || msg_type_int == 2) {
                return msg_type_int;
            }
        }
    }
    return 999;
}

int ReceiveHostResponses(void) {
    char addr_string[32];
    tPlayer_ID host_id;
    int i;
    int size;
    int error;

    while ((size = ReceiveBytes(gReceive_buffer, MAX_MESSAGE_SIZE, &gListen_address)) >= 0) {
        gReceive_buffer[size] = '\0';
        if (GetMessageTypeFromMessage(gReceive_buffer, size) != 2 || IsOurOwnMessage(gReceive_buffer, size)) {
            continue;
        }
        AddressToString(addr_string, &gListen_address);
        host_id = GetSenderOfMessage(gReceive_buffer, size);
        for (i = 0; i < gNumber_of_hosts; i++) {
            if (gHost_ids[i] == host_id) {
                break;
            }
        }
        if (i >= JOINABLE_GAMES_CAPACITY) {
            continue;
        }
        if (i == gNumber_of_hosts) {
            dr_dprintf("Adding joinable game of %s to slot #%d", addr_string, i);
            memcpy(gJoinable_games[i].addr, &gListen_address, ADDRESS_SIZE);
            gHost_ids[i] = host_id;
            gNumber_of_hosts++;
        }
        gJoinable_games[i].last_response = PDGetTotalTime();
    }
    error = GetLastSocketError();
    if (!WouldBlock(error)) {
        dr_dprintf("ReceiveHostResponses(): Error on recvfrom() - error %d", error);
        return 0;
    }
    return 1;
}

int BroadcastMessage(void) {
    int i;
    int j;
    int errors;
    char addr_string[32];

    errors = 0;
    for (i = 0; i < gNumber_of_networks; i++) {
        for (j = 0; j < COUNT_PORTS; j++) {
            if (!SendBytes(gSend_buffer, (int)strlen(gSend_buffer) + 1, &gNetworks[i], j)) {
                AddressToString(addr_string, &gNetworks[i]);
                dr_dprintf("BroadcastMessage(): Error on sendto() to %s - error %d", addr_string, GetLastSocketError());
                errors = 1;
                break;
            }
        }
    }
    return errors == 0;
}

int C2_HOOK_FASTCALL PDNetGetNextJoinGame(tNet_game_details* pGame, int pIndex) {
    static tU32 next_broadcast_time = 0;
    int i;

    if (pIndex == 0) {
        for (i = 0; i < gNumber_of_hosts;) {
            if (gJoinable_games[i].last_response + 10000 < (tU32)PDGetTotalTime()) {
                gNumber_of_hosts--;
                SDL_memmove(&gJoinable_games[i], &gJoinable_games[i + 1], (gNumber_of_hosts - i) * sizeof(tPD_net_game_info));
                SDL_memmove(&gHost_ids[i], &gHost_ids[i + 1], (gNumber_of_hosts - i) * sizeof(tPlayer_ID));
            } else {
                i++;
            }
        }
        if ((tU32)PDGetTotalTime() > next_broadcast_time) {
            next_broadcast_time = PDGetTotalTime() + 3000;
            MakeMessageToSend(1);
            BroadcastMessage();
        }
    }
    ReceiveHostResponses();
    if (gNumber_of_hosts <= pIndex) {
        return 0;
    }
    dr_dprintf("PDNetGetNextJoinGame(): Adding game.");
    memcpy(pGame->pd_net_info.addr, gJoinable_games[pIndex].addr, ADDRESS_SIZE);
    return 1;
}

int C2_HOOK_FASTCALL PDNetGetHeaderSize(void) {
    return 0;
}

tNet_message* C2_HOOK_FASTCALL PDNetGetNextMessage(tNet_game_details* pDetails, void** pSender_address) {
    char addr_str[32];
    tNet_message* msg;
    int size;

    msg = NetAllocateMessage(MAX_MESSAGE_SIZE);
    size = ReceiveBytes(msg, MAX_MESSAGE_SIZE, &gListen_address);
    if (size >= 0) {
        AddressToString(addr_str, &gListen_address);
        switch (GetMessageTypeFromMessage((const char*)msg, size)) {
        case 1:
            if (gNet_mode == eNet_mode_host && !IsOurOwnMessage((const char*)msg, size)) {
                dr_dprintf("PDNetGetNextMessage(): Replying to joiner '%s'", addr_str);
                MakeMessageToSend(2);
                if (!SendBytes(gSend_buffer, (int)strlen(gSend_buffer) + 1, &gListen_address, 0)) {
                    dr_dprintf("PDNetGetNextMessage(): Error on sendto() - error %d", GetLastSocketError());
                }
            }
            break;
        case 2:
            // no-op
            break;
        default:
            /* Something else that uses this port must not get into the game */
            if (size < (int)offsetof(tNet_message, contents) || msg->header.field_0x16 != size) {
                dr_dprintf("PDNetGetNextMessage(): Ignoring %d bytes from '%s'", size, addr_str);
                break;
            }
            gLast_received_addr = gListen_address;
            *pSender_address = &gLast_received_addr;
            return msg;
        }
    }
    msg->header.field_0x14 = 0;
    NetDisposeMessage(pDetails, msg);
    return NULL;
}

/* The players get the address of the host from the host, who can only guess it. The one where they found the game is right. */
static const void* GetReachableAddress(const tNet_game_details* pDetails, const void* pAddress) {
    int i;

    if (gNet_mode == eNet_mode_client) {
        for (i = 0; i < gNumber_of_net_players; i++) {
            if (gNet_players[i].ID == pDetails->host_ID && SameAddress(gNet_players[i].pd_net_info.addr, pAddress)) {
                return pDetails->pd_net_info.addr;
            }
        }
    }
    return pAddress;
}

int C2_HOOK_FASTCALL PDNetSendMessageToAddress(tNet_game_details* pDetails, tNet_message* pMessage, void* pAddress) {

    if (!SendBytes(pMessage, pMessage->header.field_0x16, GetReachableAddress(pDetails, pAddress), 0)) {
        dr_dprintf("PDNetSendMessageToAddress(): Error on sendto() - error %d", GetLastSocketError());
        NetDisposeMessage(pDetails, pMessage);
        return 1;
    }
    NetDisposeMessage(pDetails, pMessage);
    return 0;
}

void C2_HOOK_FASTCALL PDNetStartProducingJoinList(void) {
    dr_dprintf("PDNetStartProducingJoinList()");
    gNumber_of_hosts = 0;
    gJoinable_games = BrMemAllocate(sizeof(tPD_net_game_info) * JOINABLE_GAMES_CAPACITY, BR_MEMORY_APPLICATION);
    if (gJoinable_games == NULL) {
        PDFatalError("Can't allocate memory for joinable games");
    }
}

void C2_HOOK_FASTCALL PDNetEndJoinList(void) {
    dr_dprintf("PDNetEndJoinList()");
    if (gJoinable_games != NULL) {
        BrMemFree(gJoinable_games);
    }
    gJoinable_games = NULL;
}
