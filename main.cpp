#include <iostream>
#include <string>
#include <map>
#include <fstream>
#include <winsock2.h>
#include <curl/curl.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

map<string, string> cache;

size_t writeCallback(char* ptr, size_t size, size_t nmemb, string* data) {
    data->append(ptr, size * nmemb);
    return size * nmemb;
}

int main(int argc, char* argv[]) {

    int port = 0;
    string origin = "";

    for (int i = 1; i < argc; i++) {
        string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = stoi(argv[++i]);
        }
        else if (arg == "--origin" && i + 1 < argc) {
            origin = argv[++i];
        }
        else if (arg == "--clear-cache") {
            ofstream clearFile("clear.txt");
            clearFile.close();
            cout << "Cache clear requested." << endl;
            return 0;
        }
    }

    if (port == 0 || origin.empty()) {
        cerr << "Usage: caching-proxy --port <number> --origin <url>" << endl;
        return 1;
    }

    cout << "Starting proxy on port " << port << endl;
    cout << "Forwarding to: " << origin << endl;

    // Initialize Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed" << endl;
        return 1;
    }

    // Initialize libcurl
    curl_global_init(CURL_GLOBAL_ALL);

    // Create Socket
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 10);
    cout << "Listening on port " << port << endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);
        cout << "Client connected!" << endl;

        char buffer[4096] = {0};
        recv(clientSocket, buffer, sizeof(buffer), 0);

        string request(buffer);
        string url = request.substr(request.find(" ") + 1, request.find(" HTTP") - request.find(" ") - 1);
        cout << "URL requested: " << url << endl;

        // Check clear file
        if (ifstream("clear.txt")) {
            cache.clear();
            remove("clear.txt");
            cout << "Cache cleared!" << endl;
        }

        // Check Cache
        if (cache.find(url) != cache.end()) {
            cout << "Cache HIT: " << url << endl;
            string httpResponse = "HTTP/1.1 200 OK\r\nX-Cache: HIT\r\nConnection: close\r\n\r\n" + cache[url];
            send(clientSocket, httpResponse.c_str(), httpResponse.size(), 0);
        } else {
            cout << "Cache MISS: " << url << endl;

            CURL* curl = curl_easy_init();
            string response = "";
            string fullUrl = origin + url;

            curl_easy_setopt(curl, CURLOPT_URL, fullUrl.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
            curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(curl, CURLOPT_CAINFO, "C:/msys64/ucrt64/etc/ssl/certs/ca-bundle.crt");

            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
            CURLcode res = curl_easy_perform(curl);
            curl_easy_cleanup(curl);

            if (res != CURLE_OK) {
                cerr << "curl error: " << curl_easy_strerror(res) << endl;
                string errorResponse = "HTTP/1.1 504 Gateway Timeout\r\nConnection: close\r\n\r\nConnection to origin failed.";
                send(clientSocket, errorResponse.c_str(), errorResponse.size(), 0);
            } else {
                cache[url] = response;
                cout << "Response received, size: " << response.size() << " bytes" << endl;
                string httpResponse = "HTTP/1.1 200 OK\r\nX-Cache: MISS\r\nConnection: close\r\n\r\n" + response;
                send(clientSocket, httpResponse.c_str(), httpResponse.size(), 0);
            }
        }

        closesocket(clientSocket);
    }

    curl_global_cleanup();
    return 0;
}
