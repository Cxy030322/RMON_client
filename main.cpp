/*#define _CRT_SECURE_NO_WARNINGS
#include<iostream>
#include<fstream>
#include<WinSock2.h>
#pragma comment(lib,"ws2_32.lib")
#include<easyx.h>
using namespace std;

/*
	* 1.创建套接字socket
	* 2.连接服务器
	* 3.开始通讯
	* 4.关闭客户端
*/
/*

streamsize getFileSize(const string& filename) {
	// 以二进制模式打开文件（避免文本模式下的换行符转换影响）
	ifstream file(filename, ios::binary | ios::ate);

	// 检查文件是否成功打开
	if (!file.is_open()) {
		cerr << "无法打开文件: " << filename << endl;
		return -1; // 打开失败返回-1
	}

	// 直接返回文件指针位置（此时已在文件末尾）
	return file.tellg();
}


int main() {

	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);


	//获取桌面窗口
	HWND hDeskWND = GetDesktopWindow();
	//桌面窗口编辑
	HDC hDeskDC = GetWindowDC(hDeskWND);
	//窗口宽度
	int hDeskWidth = GetDeviceCaps(hDeskDC, HORZRES);
	//窗口高度
	int hDeskHeight = GetDeviceCaps(hDeskDC, VERTRES);
	//创建空图片
	IMAGE BackgroundImage(hDeskWidth, hDeskHeight);

	HDC hImageDC = GetImageHDC(&BackgroundImage);


	SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == client_socket) {
		cout << "create listen socket failed !!! errocode:" << GetLastError() << endl;
		return -1;
	}

	struct sockaddr_in target = { 0 };
	target.sin_family = AF_INET;
	target.sin_port = htons(8080);
	target.sin_addr.s_addr = inet_addr("127.0.0.1");

	if (-1 == connect(client_socket, (struct sockaddr*)&target, sizeof(target))) {
		cout << "connect socket failed !!! errocode:" << GetLastError() << endl;
		closesocket(client_socket);
		return -1;
	}

	while (1) {


		BitBlt(hImageDC, 0, 0, hDeskWidth, hDeskHeight, hDeskDC, 0, 0, SRCCOPY);
		saveimage(L"c.jpg", &BackgroundImage);

		FILE* fp = fopen("c.jpg", "rb");
		if (nullptr == fp) continue;
		streamsize fsize = getFileSize("c.jpg");


		int ret = send(client_socket, (char*)&fsize, sizeof(fsize), 0);
		if (ret <= 0) break;

		char buffer[1024] = { 0 };

		while (1) {

			ret = fread(buffer, 1, 1024, fp);
			if (ret <= 0) break;
			ret= send(client_socket, buffer, ret, 0);
			if (ret <= 0) {
				fclose(fp);
				goto end;
			}
		}
		
		fclose(fp);

	}
end:
	closesocket(client_socket);

	return 0;
}*/

#define _CRT_SECURE_NO_WARNINGS
#include<iostream>
#include<fstream>
#include<WinSock2.h>
#pragma comment(lib,"ws2_32.lib")
#pragma comment(lib, "libssl.lib")
#pragma comment(lib, "libcrypto.lib")
#include<easyx.h>
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/bio.h>
using namespace std;

// SSL全局初始化
bool init_ssl_library() {
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();
    return true;
}

// 创建SSL上下文
SSL_CTX* create_ssl_context(bool is_server) {
    const SSL_METHOD* method;
    SSL_CTX* ctx;

    if (is_server) {
        method = TLS_server_method();
    }
    else {
        method = TLS_client_method();
    }

    ctx = SSL_CTX_new(method);
    if (!ctx) {
        ERR_print_errors_fp(stderr);
        return nullptr;
    }

    return ctx;
}

// SSL读取函数
int ssl_read(SSL* ssl, void* buf, int num) {
    int ret = SSL_read(ssl, buf, num);
    if (ret < 0) {
        int ssl_error = SSL_get_error(ssl, ret);
        if (ssl_error != SSL_ERROR_WANT_READ && ssl_error != SSL_ERROR_WANT_WRITE) {
            return -1;
        }
        return 0;
    }
    return ret;
}

// SSL写入函数
int ssl_write(SSL* ssl, const void* buf, int num) {
    int ret = SSL_write(ssl, buf, num);
    if (ret < 0) {
        int ssl_error = SSL_get_error(ssl, ret);
        if (ssl_error != SSL_ERROR_WANT_READ && ssl_error != SSL_ERROR_WANT_WRITE) {
            return -1;
        }
        return 0;
    }
    return ret;
}

streamsize getFileSize(const string& filename) {
    ifstream file(filename, ios::binary | ios::ate);
    if (!file.is_open()) {
        cerr << "无法打开文件: " << filename << endl;
        return -1;
    }
    return file.tellg();
}

int main() {


    // 初始化SSL库
    if (!init_ssl_library()) {
        cerr << "SSL library initialization failed" << endl;
        return -1;
    }

    // 创建SSL上下文
    SSL_CTX* ssl_ctx = create_ssl_context(false);
    if (!ssl_ctx) {
        cerr << "SSL context creation failed" << endl;
        return -1;
    }

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    HWND hDeskWND = GetDesktopWindow();
    HDC hDeskDC = GetWindowDC(hDeskWND);
    int hDeskWidth = GetDeviceCaps(hDeskDC, HORZRES);
    int hDeskHeight = GetDeviceCaps(hDeskDC, VERTRES);
    IMAGE BackgroundImage(hDeskWidth, hDeskHeight);
    HDC hImageDC = GetImageHDC(&BackgroundImage);

    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (INVALID_SOCKET == client_socket) {
        cout << "create listen socket failed !!! errocode:" << GetLastError() << endl;
        SSL_CTX_free(ssl_ctx);
        return -1;
    }

    struct sockaddr_in target = { 0 };
    target.sin_family = AF_INET;
    target.sin_port = htons(8080);
    target.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (-1 == connect(client_socket, (struct sockaddr*)&target, sizeof(target))) {
        cout << "connect socket failed !!! errocode:" << GetLastError() << endl;
        closesocket(client_socket);
        SSL_CTX_free(ssl_ctx);
        return -1;
    }

    // 创建SSL对象
    SSL* ssl = SSL_new(ssl_ctx);
    SSL_set_fd(ssl, client_socket);

    // 进行SSL握手
    if (SSL_connect(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
        SSL_free(ssl);
        closesocket(client_socket);
        SSL_CTX_free(ssl_ctx);
        return -1;
    }

    cout << "SSL connection established" << endl;

    while (1) {
        BitBlt(hImageDC, 0, 0, hDeskWidth, hDeskHeight, hDeskDC, 0, 0, SRCCOPY);
        saveimage(L"c.jpg", &BackgroundImage);

        FILE* fp = fopen("c.jpg", "rb");
        if (nullptr == fp) continue;
        streamsize fsize = getFileSize("c.jpg");

        // 使用SSL写入代替send
        int ret = ssl_write(ssl, (char*)&fsize, sizeof(fsize));
        if (ret <= 0) break;

        char buffer[1024] = { 0 };

        while (1) {
            ret = fread(buffer, 1, 1024, fp);
            if (ret <= 0) break;
            ret = ssl_write(ssl, buffer, ret);
            if (ret <= 0) {
                fclose(fp);
                goto end;
            }
        }

        fclose(fp);
    }
end:
    SSL_shutdown(ssl);
    SSL_free(ssl);
    closesocket(client_socket);
    SSL_CTX_free(ssl_ctx);

    return 0;
}