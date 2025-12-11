#include "network_helper.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>
#include <cerrno>
#include <iostream>

NetworkHelper::NetworkHelper() : serverSocketfd(-1), clientSocketfd(-1) {}

NetworkHelper::~NetworkHelper() {
    closeClient();
    closeServer();
}

bool NetworkHelper::createSocket() {
    serverSocketfd = socket(AF_INET, SOCK_STREAM, 0);
    return serverSocketfd != -1;
}

bool NetworkHelper::bindSocket(int port) {
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    return bind(serverSocketfd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) == 0;
}

bool NetworkHelper::startListening() {
    return listen(serverSocketfd, 5) == 0; // backlog = 5
}

int NetworkHelper::acceptConnection() {
    struct sockaddr_in clientAddr;
    socklen_t clientLen = sizeof(clientAddr);
    
    return accept(serverSocketfd, (struct sockaddr*)&clientAddr, &clientLen);
}

bool NetworkHelper::closeServer() {
    if (serverSocketfd != -1) {
        close(serverSocketfd);
        serverSocketfd = -1;
        return true;
    }
    return false;
}

bool NetworkHelper::setClientSocket(int socket) {
    clientSocketfd = socket;
    return true;
}

bool NetworkHelper::closeClient() {
    if (clientSocketfd != -1) {
        close(clientSocketfd);
        clientSocketfd = -1;
        return true;
    }
    return false;
}

// ИСПРАВЛЕННАЯ ФУНКЦИЯ - гарантированное чтение всех данных
bool NetworkHelper::receiveData(void* buffer, size_t size) {
    if (clientSocketfd == -1) return false;
    
    char* buf = static_cast<char*>(buffer);
    size_t totalReceived = 0;
    
    while (totalReceived < size) {
        ssize_t received = recv(clientSocketfd, buf + totalReceived, size - totalReceived, 0);
        if (received <= 0) {
            if (received == 0) {
                std::cerr << "DEBUG: Connection closed by client" << std::endl;
            } else {
                std::cerr << "DEBUG: recv error: " << strerror(errno) << std::endl;
            }
            return false;
        }
        totalReceived += received;
    }
    
    return true;
}

bool NetworkHelper::sendData(const void* data, size_t size) {
    if (clientSocketfd == -1) return false;
    
    const char* buf = static_cast<const char*>(data);
    size_t totalSent = 0;
    
    while (totalSent < size) {
        ssize_t sent = send(clientSocketfd, buf + totalSent, size - totalSent, 0);
        if (sent <= 0) {
            std::cerr << "DEBUG: send error: " << strerror(errno) << std::endl;
            return false;
        }
        totalSent += sent;
    }
    
    return true;
}

bool NetworkHelper::sendString(const std::string& str) {
    return sendData(str.c_str(), str.length());
}

std::string NetworkHelper::receiveString(size_t maxLength) {
    if (clientSocketfd == -1) return "";
    
    std::vector<char> buffer(maxLength);
    ssize_t received = recv(clientSocketfd, buffer.data(), maxLength, 0);
    
    if (received > 0) {
        return std::string(buffer.data(), received);
    }
    return "";
}

// ИСПРАВЛЕНО: клиент НЕ использует htonl, отправляет в host byte order
bool NetworkHelper::receiveUint32(uint32_t& value) {
    // Просто читаем как есть
    if (!receiveData(&value, sizeof(value))) {
        return false;
    }
    
    // Отладочный вывод
    std::cout << "DEBUG receiveUint32: value = " << value 
              << " (hex: 0x" << std::hex << value << std::dec << ")" << std::endl;
    
    return true;
}

bool NetworkHelper::sendUint32(uint32_t value) {
    // Отправляем как есть
    std::cout << "DEBUG sendUint32: sending value = " << value << std::endl;
    return sendData(&value, sizeof(value));
}

// ИСПРАВЛЕНО: клиент НЕ использует преобразование
bool NetworkHelper::receiveUint64(uint64_t& value) {
    if (!receiveData(&value, sizeof(value))) {
        return false;
    }
    
    // Отладочный вывод
    std::cout << "DEBUG receiveUint64: value = " << value << std::endl;
    
    return true;
}

bool NetworkHelper::sendUint64(uint64_t value) {
    std::cout << "DEBUG sendUint64: sending value = " << value << std::endl;
    return sendData(&value, sizeof(value));
}

bool NetworkHelper::sendVector(const std::vector<uint64_t>& vector) {
    for (uint64_t value : vector) {
        if (!sendUint64(value)) {
            return false;
        }
    }
    return true;
}

bool NetworkHelper::receiveVector(std::vector<uint64_t>& vector, uint32_t size) {
    vector.resize(size);
    for (uint32_t i = 0; i < size; i++) {
        if (!receiveUint64(vector[i])) {
            return false;
        }
        // Отладочный вывод первых нескольких элементов
        if (i < 3 && size > 1) {
            std::cout << "DEBUG receiveVector: element[" << i << "] = " << vector[i] << std::endl;
        }
    }
    if (size > 0) {
        std::cout << "DEBUG: Received vector with " << size << " elements" << std::endl;
    }
    return true;
}
