#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cerrno>
#include <fstream> 

const int PORT = 8080;
const int BUFFER_SIZE = 1024;


class Server{
    private:
        int server_fd;
        struct sockaddr_in address;
        std::ofstream history;
    public:
        Server(): server_fd(0){
            memset(&address, 0, sizeof(address));
            address.sin_family = AF_INET;
            history.open("history.txt", std::ios::app);
            if(!history.is_open()){
                std::cout << "Файл истории не открылся" << std::endl;
            }


        }
        ~Server(){
            if(server_fd > 0){
                close(server_fd);
            }
            if(history.is_open()){
                history.close();
            }
        }
        bool CreateSocket(){
            server_fd = socket(AF_INET, SOCK_STREAM, 0);
            if(server_fd  < 0){
                std::cout << "Сокет создался с ошибкой" << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сокет создан" << std::endl;
            return 1;
        }

        bool SetSocketOpt(){
            int opt = 1;

            if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
                std::cout << "Настройка сокета не удалась. " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сокет настроен" << std::endl;
            return 1;
        }

        bool BindSocker(int port){
            address.sin_addr.s_addr = INADDR_ANY;
            address.sin_port = htons(port);
            if(bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0){
                std::cout << "Ошибка привязки " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Привязка прошла успешно" << std::endl;
            return 1;
            
        }

        bool StartListening(){
            if(listen(server_fd, 5) < 0){
                std::cout << "Почему-то мы не можем слышать. Ошибка: " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сервер вас слушает" << std::endl;
            return 1;
        }

        bool AcceptClient(){
            std::cout << "Ожидаем клиента" << std::endl;
            int client = accept(server_fd, nullptr, nullptr);
            if(client < 0){
                std::cout << "Клиент не смог подключиться " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Клиент подключился" << std::endl;
            Communication(client);
            close(client);
            return 1;
        }

        bool Communication(int client_socket){
            char buf[BUFFER_SIZE] = {0};
            while (true)
            {
                int reader = read(client_socket, buf, BUFFER_SIZE);
                if(reader < 0){
                    std::cout << "Ошибка чтения" << strerror(errno) << std::endl;
                    return 0;
                }else if(reader == 0){
                    std::cout << "Клиент отключился" << std::endl;
                    return 1;
                }
                std::cout << "Сообщение получено" << std::endl;
                buf[reader] = '\0';

                if(history.is_open()){
                    history << "Клиент: " << buf << std::endl;
                }

                if(strcmp(buf, "exit") == 0){
                    std::cout << "Клиент ушел" << std::endl;
                    break;
                }

                const char* respons = "pong";
                if(send(client_socket, respons, strlen(respons), 0) < 0){
                    std::cout << "Ошибка отправки: " << strerror(errno) << std::endl;
                    return 0;
                }
                std::cout << "pong отправлен" << std::endl;
                if(history.is_open()){
                    history << "Сервер: pong" << std::endl;
                }
            }
            return 1;

        }
};

int main(){
    std::cout << "Start " << std::endl;
    Server server;
    if(!server.CreateSocket()){
        return 1;
    }
    if(!server.SetSocketOpt()){
        return 1;
    }
    if(!server.BindSocker(PORT)){
        return 1;
    }
    std::cout << "Сервер готов к работе" << std::endl;

    if(!server.StartListening()){
        return 1;
    }
    if(!server.AcceptClient()){
        return 1;
    }

}