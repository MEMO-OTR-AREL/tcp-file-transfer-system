#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <filesystem>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketType = SOCKET;
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
using SocketType = int;
#endif

bool initializeSockets() {
#ifdef _WIN32
    WSADATA wsaData;
    return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0;
#else
    return true;
#endif
}

void cleanupSockets() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void closeSocket(SocketType socket) {
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

bool isInvalidSocket(SocketType socket) {
#ifdef _WIN32
    return socket == INVALID_SOCKET;
#else
    return socket == -1;
#endif
}

uint32_t calculateChecksum(const std::string& fileName) {
    std::ifstream file(fileName, std::ios::binary);

    if (!file.is_open()) {
        return 0;
    }

    uint32_t checksum = 0;
    char byte;

    while (file.get(byte)) {
        checksum += static_cast<unsigned char>(byte);
    }

    return checksum;
}

bool verifyChecksum(uint32_t clientChecksum, uint32_t serverChecksum) {
    return clientChecksum == serverChecksum;
}

bool sendAll(SocketType socket, const char* data, int totalBytes) {
    int bytesSent = 0;

    while (bytesSent < totalBytes) {
        int result = send(
            socket,
            data + bytesSent,
            totalBytes - bytesSent,
            0
        );

        if (result <= 0) {
            return false;
        }

        bytesSent += result;
    }

    return true;
}

void decodeFileInfo(
    const std::string& fileInfo,
    std::string& fileName,
    long long& fileSize,
    uint32_t& checksum
) {
    size_t firstNewLine = fileInfo.find('\n');
    size_t secondNewLine = fileInfo.find('\n', firstNewLine + 1);
    size_t thirdNewLine = fileInfo.find('\n', secondNewLine + 1);

    fileName = fileInfo.substr(0, firstNewLine);

    fileSize = std::stoll(
        fileInfo.substr(
            firstNewLine + 1,
            secondNewLine - firstNewLine - 1
        )
    );

    checksum = std::stoul(
        fileInfo.substr(
            secondNewLine + 1,
            thirdNewLine - secondNewLine - 1
        )
    );
}

bool receiveFile(SocketType clientSocket) {
    std::string fileInfo;
    char infoBuffer[1];

    while (true) {
        int bytesReceived = recv(
            clientSocket,
            infoBuffer,
            1,
            0
        );

        if (bytesReceived <= 0) {
            std::cerr
                << "[SERVER] File information could not be received."
                << std::endl;
            return false;
        }

        fileInfo += infoBuffer[0];

        int newLineCount = 0;

        for (char c : fileInfo) {
            if (c == '\n') {
                newLineCount++;
            }
        }

        if (newLineCount == 3) {
            break;
        }
    }

    std::string fileName;
    long long fileSize;
    uint32_t clientChecksum;

    decodeFileInfo(
        fileInfo,
        fileName,
        fileSize,
        clientChecksum
    );

    std::cout << "[SERVER] File name: " << fileName << std::endl;
    std::cout << "[SERVER] File size: " << fileSize << " bytes" << std::endl;
    std::cout << "[SERVER] Client checksum: " << clientChecksum << std::endl;

    std::filesystem::path saveDirectory = "received_files";
    std::filesystem::create_directories(saveDirectory);

    std::filesystem::path receivedFileName =
        std::filesystem::path(fileName).filename();

    std::filesystem::path savePath =
        saveDirectory / receivedFileName;

    std::ofstream outputFile(savePath, std::ios::binary);

    if (!outputFile.is_open()) {
        std::cerr << "[SERVER] File could not be created." << std::endl;
        return false;
    }

    const int chunkSize = 1024;
    char buffer[chunkSize];
    long long totalBytesReceived = 0;

    while (totalBytesReceived < fileSize) {
        long long remainingBytes =
            fileSize - totalBytesReceived;

        int bytesToReceive;

        if (remainingBytes < static_cast<long long>(sizeof(buffer))) {
            bytesToReceive =
                static_cast<int>(remainingBytes);
        } else {
            bytesToReceive = sizeof(buffer);
        }

        int bytesReceived = recv(
            clientSocket,
            buffer,
            bytesToReceive,
            0
        );

        if (bytesReceived <= 0) {
            std::cerr << "[SERVER] File transfer failed." << std::endl;
            outputFile.close();
            return false;
        }

        outputFile.write(buffer, bytesReceived);
        totalBytesReceived += bytesReceived;
    }

    outputFile.close();

    std::cout << "[SERVER] File received successfully." << std::endl;
    std::cout << "[SERVER] Saved to: " << savePath.string() << std::endl;

    uint32_t serverChecksum =
        calculateChecksum(savePath.string());

    std::cout
        << "[SERVER] Server checksum: "
        << serverChecksum
        << std::endl;

    if (verifyChecksum(clientChecksum, serverChecksum)) {
        std::cout
            << "[SERVER] Checksum verified successfully."
            << std::endl;

        std::string result = "SUCCESS";

        return sendAll(
            clientSocket,
            result.c_str(),
            static_cast<int>(result.size())
        );
    }

    std::cout
        << "[SERVER] Checksum verification failed."
        << std::endl;

    std::string result = "CHECKSUM_ERROR";

    sendAll(
        clientSocket,
        result.c_str(),
        static_cast<int>(result.size())
    );

    return false;
}

int main() {
    std::cout << "[SERVER] Program started." << std::endl;

    if (!initializeSockets()) {
        std::cerr
            << "[SERVER] Socket system initialization failed."
            << std::endl;
        return 1;
    }

    SocketType serverSocket =
        socket(AF_INET, SOCK_STREAM, 0);

    if (isInvalidSocket(serverSocket)) {
        std::cerr << "[SERVER] Socket creation failed." << std::endl;
        cleanupSockets();
        return 1;
    }

    std::cout
        << "[SERVER] Socket created successfully."
        << std::endl;

    int serverPort;

    std::cout << "[SERVER] Enter port: ";
    std::cin >> serverPort;

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(serverPort);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(
            serverSocket,
            reinterpret_cast<sockaddr*>(&serverAddress),
            sizeof(serverAddress)
        ) == -1) {

        std::cerr << "[SERVER] Bind failed." << std::endl;
        closeSocket(serverSocket);
        cleanupSockets();
        return 1;
    }

    std::cout
        << "[SERVER] Socket bound to port "
        << serverPort
        << "."
        << std::endl;

    if (listen(serverSocket, 5) == -1) {
        std::cerr << "[SERVER] Listen failed." << std::endl;
        closeSocket(serverSocket);
        cleanupSockets();
        return 1;
    }

    while (true) {
        std::cout
            << "[SERVER] Waiting for a client connection..."
            << std::endl;

        SocketType clientSocket =
            accept(serverSocket, nullptr, nullptr);

        if (isInvalidSocket(clientSocket)) {
            std::cerr
                << "[SERVER] Client connection failed."
                << std::endl;
            continue;
        }

        std::cout
            << "[SERVER] Client connected successfully."
            << std::endl;

        receiveFile(clientSocket);

        closeSocket(clientSocket);

        std::cout
            << "[SERVER] Client disconnected."
            << std::endl;
    }

    closeSocket(serverSocket);
    cleanupSockets();

    return 0;
}