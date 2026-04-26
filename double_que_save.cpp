#include <deque>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <map>
#include <iostream>
#include <cstring>
#include <fstream>
#include <ctime>

#include <WinSock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "Ws2_32.lib")
#define PORT 12345
#include <vector>
using namespace std;
SOCKET sock_server;
#include <stdbool.h>
#include <unistd.h>
#undef main
char ax[1] = {'a'};




ifstream infile;
int x = 0;
int index = 0;
int offset = 0;
uint8_t audio_buf[960]; // �㹻��Ļ�����

// static uint32_t DataLength =  sizeof(data2) - 0x2c;
// static uint8_t *DataAddress = (uint8_t*) (data2 + 0x2c);


typedef struct
{
    uint32_t ChunkID;   // chunk id;ÕâÀï¹Ì¶¨Îª"RIFF",¼´0X46464952
    uint32_t ChunkSize; // ¼¯ºÏ´óÐ¡;ÎÄ¼þ×Ü´óÐ¡-8
    uint32_t Format;    // ¸ñÊ½;WAVE,¼´0X45564157
} ChunkRIFF;
// fmt¿é
typedef struct
{
    uint32_t ChunkID;       // chunk id;ÕâÀï¹Ì¶¨Îª"fmt ",¼´0X20746D66
    uint32_t ChunkSize;     // ×Ó¼¯ºÏ´óÐ¡(²»°üÀ¨IDºÍSize);ÕâÀïÎª:20.
    uint16_t AudioFormat;   // ÒôÆµ¸ñÊ½;0X01,±íÊ¾ÏßÐÔPCM;0X11±íÊ¾IMA ADPCM
    uint16_t NumOfChannels; // Í¨µÀÊýÁ¿;1,±íÊ¾µ¥ÉùµÀ;2,±íÊ¾Ë«ÉùµÀ;
    uint32_t SampleRate;    // ²ÉÑùÂÊ;0X1F40,±íÊ¾8Khz
    uint32_t ByteRate;      // ×Ö½ÚËÙÂÊ;
    uint16_t BlockAlign;    // ¿é¶ÔÆë(×Ö½Ú);
    uint16_t BitsPerSample; // µ¥¸ö²ÉÑùÊý¾Ý´óÐ¡;4Î»ADPCM,ÉèÖÃÎª4
    //	uint16_t ByteExtraData;		//¸½¼ÓµÄÊý¾Ý×Ö½Ú;2¸ö; ÏßÐÔPCM,Ã»ÓÐÕâ¸ö²ÎÊý
} ChunkFMT;
// fact¿é
typedef struct
{
    uint32_t ChunkID;      // chunk id;ÕâÀï¹Ì¶¨Îª"fact",¼´0X74636166;
    uint32_t ChunkSize;    // ×Ó¼¯ºÏ´óÐ¡(²»°üÀ¨IDºÍSize);ÕâÀïÎª:4.
    uint32_t NumOfSamples; // ²ÉÑùµÄÊýÁ¿;
} ChunkFACT;
// LIST¿é
typedef struct
{
    uint32_t ChunkID;   // chunk id;ÕâÀï¹Ì¶¨Îª"LIST",¼´0X74636166;
    uint32_t ChunkSize; // ×Ó¼¯ºÏ´óÐ¡(²»°üÀ¨IDºÍSize);ÕâÀïÎª:4.
} ChunkLIST;

// data¿é
typedef struct
{
    uint32_t ChunkID;   // chunk id;ÕâÀï¹Ì¶¨Îª"data",¼´0X5453494C
    uint32_t ChunkSize; // ×Ó¼¯ºÏ´óÐ¡(²»°üÀ¨IDºÍSize)
} ChunkDATA;
typedef struct
{
    ChunkRIFF riff; // riff¿é
    ChunkFMT fmt;   // fmt¿é
    //	ChunkFACT fact;	//fact¿é ÏßÐÔPCM,Ã»ÓÐÕâ¸ö½á¹¹Ìå
    ChunkDATA data; // data¿é
} __WaveHeader;

char file_read[960];
void recoder_wav_init(__WaveHeader *wavhead) // ³õÊ¼»¯WAVÍ·
{
    wavhead->riff.ChunkID = 0X46464952;                  //"RIFF"
    wavhead->riff.ChunkSize = 0;                         // »¹Î´È·¶¨,×îºóÐèÒª¼ÆËã
    wavhead->riff.Format = 0X45564157;                   //"WAVE"
    wavhead->fmt.ChunkID = 0X20746D66;                   //"fmt "
    wavhead->fmt.ChunkSize = 16;                         // ´óÐ¡Îª16¸ö×Ö½Ú
    wavhead->fmt.AudioFormat = 0X01;                     // 0X01,±íÊ¾PCM;0X01,±íÊ¾IMA ADPCM
    wavhead->fmt.NumOfChannels = 2;                      // Ë«ÉùµÀ
    wavhead->fmt.SampleRate = 16000;                     // 16Khz²ÉÑùÂÊ ²ÉÑùËÙÂÊ
    wavhead->fmt.ByteRate = wavhead->fmt.SampleRate * 4; // ×Ö½ÚËÙÂÊ=²ÉÑùÂÊ*Í¨µÀÊý*(ADCÎ»Êý/8)
    wavhead->fmt.BlockAlign = 4;                         // ¿é´óÐ¡=Í¨µÀÊý*(ADCÎ»Êý/8)
    wavhead->fmt.BitsPerSample = 16;                     // 16Î»PCM
    wavhead->data.ChunkID = 0X61746164;                  //"data"
    wavhead->data.ChunkSize = 0;                         // Êý¾Ý´óÐ¡,»¹ÐèÒª¼ÆËã
}

std::string getHourlyFileName()
{

    time_t now = time(nullptr);
    struct tm *tm_info = localtime(&now);

    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y_%m_%d_%H_%M_%S.wav", tm_info);

    return string(buffer);
}

// �������̺߳��������Ҷ˴棩
void producer_right()
{
    static sockaddr_in addrClient;
    static int len_sock = sizeof(sockaddr_in);
    // ���ճɹ�������clientͨѶ��socket
    static SOCKET con = accept(sock_server, (SOCKADDR *)&addrClient, &len_sock);
    __WaveHeader *wavhead = 0;

    wavhead = (__WaveHeader *)malloc(sizeof(__WaveHeader)); // ¿ª±Ù__WaveHeader×Ö½ÚµÄÄÚ´æÇøÓò
    recoder_wav_init(wavhead);

    std::ofstream file;
    string filename = getHourlyFileName();
    file.open(filename, std::ios::binary);
    int size = 0;
    int kkk = 0 ;
    if (file.is_open())
    {
        // ֱ��д�������ṹ��
        file.write(reinterpret_cast<char *>(wavhead), sizeof(__WaveHeader));
        std::cout << "�ṹ��д��ɹ���" << std::endl;
    }
    else
    {
        std::cout << "�޷����ļ���" << std::endl;
    }

    for (int i = 1; i < 10000000; i++)
    {

        
        size += 960;

	// if (DataLength >= 960) {
	// 	memcpy(file_read, DataAddress, 960);
	// 	DataLength -= 960;
	// 	DataAddress += 960;
	// } else {

	// 	DataLength = sizeof(data2) - 0x2c;
	// 	DataAddress = (uint8_t*) (data2 + 0x2c);
	// 	memcpy(file_read, DataAddress, 960);
	// }


                if (infile.read(file_read, 960))
                {

                  ;
                }
                else
                {
                    printf("failed %d\n",infile.gcount());
                    infile.clear();

                 infile.seekg(44,ios::beg);
                }


              send(con, file_read, sizeof(file_read), 0); // ���ͻ��˷���һ����Ϣ

        //send(con, ax, sizeof(ax), 0); // ���ͻ��˷���һ����Ϣ
        int ret = recv(con, (char *)(audio_buf), 960, 0);
        //memcpy(&kkk, (char *)(audio_buf), sizeof(int));
       // printf("%d-->\r\n", kkk);

if (ret == -1) {
    int err = WSAGetLastError();
    printf("recv ʧ�ܣ�Windows ������: %d\n", err);
}

        if (ret == 960)
            file.write((char *)audio_buf, sizeof(audio_buf));
        else
        {
                        printf("%d--->fff\r\n", ret);

            break;
        }
        // if (i > kkk)
        // {
        //     Sleep(80);
        //     cout<<"big"<<endl;
        // }
        if ((i % 1000) == 0)
        {

            cout << i / 1000 << endl;
        }

        if (i % 4000 == 0)
        {
            cout << i << endl;
            file.seekp(0, std::ios::beg);
            wavhead->riff.ChunkSize = 36 + size;
            file.write(reinterpret_cast<char *>(wavhead), sizeof(__WaveHeader));
            file.close();
            string filename = getHourlyFileName();
            file.open(filename, std::ios::binary);
            if (file.is_open())
            {
                // ֱ��д�������ṹ��
                file.write(reinterpret_cast<char *>(wavhead), sizeof(__WaveHeader));
                std::cout << "�ṹ��д��ɹ���" << std::endl;
            }
            size = 0;
        }
    }

    std::cout << "�������߳����!" << std::endl;
}

int main(int argc, char *argv[])
{


    infile.open("jingwei.wav", std::ios::binary | std::ios::ate);

    if (!infile.is_open())
    {
        printf("open file failed \n");
    }
    else
    {
        printf("open success \n");
    }

    infile.seekg(44);

    const char *filename = argv[1];

    WSADATA wsaData;
    WORD wVersionRequested = MAKEWORD(2, 2);
    if (WSAStartup(wVersionRequested, &wsaData) != 0)
    {
        std::cout << "����winsock.dllʧ�ܣ�" << std::endl;
        return 0;
    }
    // �����׽���
    if ((sock_server = socket(AF_INET, SOCK_STREAM, 0)) == SOCKET_ERROR)
    {
        std::cout << "�����׽���ʧ�ܣ�������룺" << WSAGetLastError() << std::endl;
        WSACleanup();
        return 0;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(12345);
    addr.sin_addr.S_un.S_addr = inet_addr(filename); // �����ʮ����ת��32λunsigned int

    if (SOCKET_ERROR == bind(sock_server, (SOCKADDR *)&addr, sizeof(sockaddr_in)))
    {
        std::cout << "��ַ��ʧ�ܣ�������룺" << WSAGetLastError() << std::endl;
        closesocket(sock_server);
        WSACleanup();
        return 0;
    }
    // ���׽�����Ϊ����״̬
    listen(sock_server, 5);
    std::thread producer_thread(producer_right);

    producer_thread.join();
    sleep(1);

    return 0;
}