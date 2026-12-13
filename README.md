# TCP File Transfer System

This project is a TCP-based client-server file transfer system developed in C++ using socket programming.

The system allows a client to connect to a server, select a file, and transfer it over a TCP connection. The received file is checked using checksum verification to confirm file integrity.

The project supports both Windows and macOS socket environments.

## Features

- TCP client-server communication
- Configurable server IP address and port
- Text and binary file transfer
- File name and file size transfer
- File information encoding and decoding
- File transfer in 1024-byte chunks
- Checksum calculation and verification
- Transfer progress display on the client
- Transfer status (`SUCCESS` / `CHECKSUM_ERROR`)
- Automatic `received_files` directory
- Server remains active for new client connections
- Windows and macOS support

## How It Works

1. The server starts and listens on the selected port.
2. The client connects to the server using an IP address and port number.
3. The client selects a file and calculates its checksum.
4. The file name, file size, and checksum are encoded and sent to the server.
5. The file is transferred in 1024-byte chunks.
6. The client displays the transfer progress.
7. The server decodes the file information and saves the received file in the `received_files` directory.
8. The server calculates the checksum of the received file.
9. The client and server checksum values are compared.
10. The server sends `SUCCESS` or `CHECKSUM_ERROR` to the client.
11. After the client disconnects, the server continues waiting for another client connection.

## Project Structure

```text
tcp-file-transfer-system/
├── src/
│   ├── client.cpp
│   └── server.cpp
├── received_files/
├── HELP.txt
├── sample.jpg
├── test.txt
├── test2.txt
├── .gitignore
└── README.md

## Compile and Run

See `HELP.txt` for Windows and macOS compile and run instructions.