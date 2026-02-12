// stdio.h: Standart giris/cikis kutuphanesi (printf, fopen, fread, fclose)
#include <stdio.h>

// winsock2.h: Windows Socket kutuphanesi (TCP/IP ag iletisimi icin)
#include <winsock2.h>

// stdint.h: Sabit boyutlu tamsayi tipleri (uint32_t gibi)
#include <stdint.h>

// stdlib.h: Dinamik bellek yonetimi (malloc, free)
#include <stdlib.h>

// string.h: String islem fonksiyonlari (strlen)
#include <string.h>

// --- THREAD FONKSIYONU: Her baglanan musteriye ayri thread ile dosya gonderir ---
DWORD WINAPI DosyaGonderici(LPVOID lpParam) {
    
    // Parametre olarak gelen soket adresini oku ve bellegi serbest birak
    SOCKET musteri_soketi = *(SOCKET*)lpParam;
    free(lpParam); // Dinamik olarak ayrilan hafizayi temizle

    printf("\n[THREAD] Isci isbasi yapti! Soket ID: %d\n", musteri_soketi);

    // ADIM 1: DOSYA ADINI CLIENT'A GONDER
    printf("[THREAD] Dosya adi gonderiliyor...\n");
    const char *dosya_adi = "logo.png";
    int iResult_send = send(musteri_soketi, dosya_adi, strlen(dosya_adi), 0);
    if (iResult_send == SOCKET_ERROR) {
        printf("[THREAD] Hata: Dosya adi gonderilemedi!\n");
        closesocket(musteri_soketi);
        return 1;
    }

    // ADIM 2: CLIENT'TAN ONAY MESAJINI AL
    char buffer[1024];
    int iResult_recv = recv(musteri_soketi, buffer, sizeof(buffer), 0);
    if (iResult_recv > 0) {
        buffer[iResult_recv] = '\0';
        printf("[THREAD] Musteriden mesaj: %s\n", buffer);
    }

    // ADIM 3: DOSYAYI BINARY MODDA AC VE BOYUTUNU HESAPLA
    FILE *file = fopen(dosya_adi, "rb");
    if (file == NULL) {
        printf("[THREAD] Hata: Dosya acilamadi!\n");
        closesocket(musteri_soketi);
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    rewind(file);
    printf("[THREAD] Dosya boyutu: %ld byte\n", file_size);

    // ADIM 4: DOSYA ICERIGI ICIN BELLEKTEN YER AYIR VE OKU
    char *read_buffer = (char *)malloc(file_size);
    if (read_buffer == NULL) {
        printf("[THREAD] Hata: Bellek ayrilamadi!\n");
        fclose(file);
        closesocket(musteri_soketi);
        return 1;
    }
    fread(read_buffer, 1, file_size, file);
    if(ferror(file)) {
        printf("[THREAD] Hata: Dosya okunamadi!\n");
        free(read_buffer);
        fclose(file);
        closesocket(musteri_soketi);
        return 1;
    }

    // ADIM 5: DOSYA BOYUTUNU AG BYTE SIRALAMASINA CEVIRIP GONDER (4 byte uint32_t)
    uint32_t net_file_size = htonl(file_size);
    int iResult_send2 = send(musteri_soketi, (const char *)&net_file_size, sizeof(net_file_size), 0);
    if (iResult_send2 == SOCKET_ERROR) {
        printf("[THREAD] Hata: Dosya boyutu gonderilemedi!\n");
        free(read_buffer);
        fclose(file);
        closesocket(musteri_soketi);
        return 1;
    }


    // ADIM 6: DOSYA ICERIGINI CLIENT'A GONDER
    int iResult_send3 = send(musteri_soketi, read_buffer, file_size, 0);
    if (iResult_send3 == SOCKET_ERROR) {
        printf("[THREAD] Hata: Dosya gonderilemedi!\n");
        free(read_buffer);
        fclose(file);
        closesocket(musteri_soketi);
        return 1;
    }else {
        printf("[THREAD] Dosya basariyla gonderildi!\n");
    }


    // ADIM 7: TEMIZLIK - Bellek, dosya ve soket kaynaklarini serbest birak
    free(read_buffer);
    fclose(file);
    closesocket(musteri_soketi); // Bu musteriye ait soketi kapat
    printf("[THREAD] Musteri ugurlandi. Isci gorevini tamamladi.\n");
    return 0;
}

// --- ANA FONKSIYON ---
int main()
{
    WSADATA wsa;
    SOCKET s;
    struct sockaddr_in server;

    printf("\n--- Muta Server (Multi-Thread) Baslatiliyor ---\n");

    // ADIM 1: WINSOCK KUTUPHANESINI BASLAT (Versiyon 2.2)
    WSAStartup(MAKEWORD(2, 2), &wsa);
    // ADIM 2: TCP SOKETI OLUSTUR (AF_INET = IPv4, SOCK_STREAM = TCP)
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET) {
        printf("Socket olusturulamadi!\n");
        WSACleanup();
        return 1;
    }

    // ADIM 3: SUNUCU ADRES BILGILERINI YAPILANDIR
    server.sin_family = AF_INET;           // IPv4 protokolu
    server.sin_addr.s_addr = INADDR_ANY;   // Tum ag arayuzlerinden dinle
    server.sin_port = htons(8081);         // Port 8081 (ag byte siralamasina cevir)

    // ADIM 4: SOKETI ADRESE BAGLA (BIND)
    int iResult_bin = bind(s, (struct sockaddr *)&server, sizeof(server));
    if (iResult_bin == SOCKET_ERROR) {
        printf("Bind hatasi!\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }

    // ADIM 5: DINLEMEYE BASLA (Maksimum 5 bekleyen baglanti kuyrugu)
    int iResult_listen = listen(s, 5);
    if (iResult_listen == SOCKET_ERROR) {
        printf("Listen hatasi!\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }

    printf("[MAIN] Sunucu 8081 portunda dinliyor...\n");

    // --- SONSUZ DONGU: Surekli yeni musterileri kabul et ---
    while (1)
    {
        printf("\n[MAIN] Patron kapida musteri bekliyor...\n");

        struct sockaddr_in client;
        int addrlen = sizeof(client);

        // Gelen baglanti istegini kabul et (blocking: musteri gelene kadar bekler)
        SOCKET new_socket = accept(s, (struct sockaddr *)&client, &addrlen);

        if (new_socket == INVALID_SOCKET) {
            printf("Baglanti hatasi!\n");
            continue;
        }

        printf("[MAIN] Musteri yakalandi! (ID: %d)\n", new_socket);

        // Musteri soketini heap'te kopyala (thread'e parametre olarak gonderilecek)
        SOCKET *thread_sock = malloc(sizeof(SOCKET));
        if(thread_sock == NULL) {
            printf("Hata: Bellek ayrilamadi!\n");
            closesocket(new_socket);
            closesocket(s);
            WSACleanup();
            return 1;
        }

        *thread_sock = new_socket;

        // Yeni thread olustur: DosyaGonderici fonksiyonunu calistir
        // Main thread hemen dongude basa doner, yeni musteriyi beklemeye devam eder
        HANDLE hThread = CreateThread(NULL, 0, DosyaGonderici, thread_sock, 0, NULL);
        if (hThread == NULL)
        {
            printf("Hata: Thread olusturulamadi!\n");
            free(thread_sock);
            closesocket(new_socket);
        }else{
            CloseHandle(hThread); // Handle'i serbest birak, thread bagimsiz calisacak
        }
    }

    // Temizlik (sonsuz dongu nedeniyle buraya normalde ulasilmaz)
    closesocket(s);
    WSACleanup();
    return 0;
}