// stdio.h: Standart giris/cikis kutuphanesi (printf, fopen, fwrite, fclose)
#include <stdio.h>

// winsock2.h: Windows Socket kutuphanesi (TCP/IP ag iletisimi icin)
#include <winsock2.h>

// stdint.h: Sabit boyutlu tamsayi tipleri (uint32_t gibi)
#include <stdint.h>

// stdlib.h: Dinamik bellek yonetimi (malloc, free)
#include <stdlib.h>

// string.h: String islem fonksiyonlari (strlen, snprintf)
#include <string.h>

int main(){

    // ADIM 1: WINSOCK KUTUPHANESINI BASLAT (Versiyon 2.2)
    WSADATA wsa;
    if(WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        printf("Hata: Winsock baslatilamadi. Hata Kodu: %d", WSAGetLastError());
        return 1;
    }

    // ADIM 2: TCP SOKETI OLUSTUR (AF_INET = IPv4, SOCK_STREAM = TCP)
    SOCKET s=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    
    // ADIM 3: SUNUCU ADRES BILGILERINI YAPILANDIR
    struct sockaddr_in server;
    server.sin_family = AF_INET;           // IPv4 protokolu
    server.sin_port = htons(8081);         // Port 8081 (ag byte siralamasina cevir)
    server.sin_addr.s_addr = inet_addr("127.0.0.1"); // Localhost (sunucu ayni makinede)

    // ADIM 4: SUNUCUYA TCP BAGLANTISI KUR
    int sonuc=connect(s, (const struct sockaddr*)&server, sizeof(server));

    if(sonuc==SOCKET_ERROR){
        printf("Hata Baglanti Saglanamadi.Hata Kodu:%d",WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }
    
    printf("Baglanti basarili!\n");

    // ADIM 5: SUNUCUDAN DOSYA ADINI AL
    char file_name[256]; 
    int iResula=recv(s, file_name, sizeof(file_name) - 1, 0); 
    if (iResula==SOCKET_ERROR)
    {
        printf("Hata! Gelen veri dinlenemedi. Hata Kodu: %d",WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    // ADIM 6: SUNUCUYA ONAY MESAJI GONDER
    char *mesaj = "ok";
    int get_mesaj = send(s, mesaj, strlen(mesaj), 0); 
    if(get_mesaj == SOCKET_ERROR) {
        printf("Hata! Mesaj gonderilemedi. Hata Kodu: %d", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }

    file_name[iResula] = '\0'; // String sonlandirici ekle
    printf("\nTamamlandi. Dosya adi alindi: %s\n", file_name);
    
    // ADIM 7: KAYIT ADINI OLUSTUR (orijinal dosya ezilmesin diye "demo_" oneki ekle)
    char save_name[300];
    snprintf(save_name, sizeof(save_name), "demo_%s", file_name);
    
    // ADIM 8: DOSYAYI BINARY YAZMA MODUNDA OLUSTUR
    FILE *file = fopen(save_name, "wb");
    if(file == NULL) {
        printf("Hata! Dosya acilamadi.\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }
    
    // ADIM 9: DOSYA BOYUTUNU AL (4 byte uint32_t, ag byte siralamasinda)
    uint32_t net_file_size;
    int iResult = recv(s, (char*)&net_file_size, sizeof(net_file_size), 0);

    if (iResult > 0)
    {
        // ntohl(): Ag byte siralamasini (big-endian) yerel formata cevir
        uint32_t file_size = ntohl(net_file_size);
        printf("Basarili! Server'dan gelen dosya boyutu: %u byte\n", file_size);

        // ADIM 10: DOSYA ICERIGI ICIN BELLEKTEN YER AYIR
        char *file_data = (char*)malloc(file_size + 1);
        
        if(file_data != NULL) {
            printf("Veri aliniyor...\n");
            
            int total_received = 0;    // Toplam alinan byte
            int bytes_left = file_size; // Kalan byte
            char *data_ptr = file_data; // Yazma pozisyonu pointer'i

            printf("Veri indirme dongusu basliyor.");

            // ADIM 11: DONGU ILE VERI AL (TCP parcali gonderebilir, tum veri gelene kadar tekrarla)
            while (total_received < file_size) {
                int get_data=recv(s, data_ptr, bytes_left, 0);
                if(get_data <=0){
                    printf("Hata! Baglanti koptu veya veri bitti.\n");
                    break;
                }
                total_received +=get_data;
                bytes_left -=get_data;
                data_ptr +=get_data;

                printf("\rIndiriliyor: %d/%d byte", total_received, file_size);
            }
            printf("Indirme Tamamlandi");

            // ADIM 12: BELLEKTEKI VERIYI DOSYAYA YAZ
            if(total_received > 0) {
                fwrite(file_data, 1, file_size, file);
                
                printf("Dosya icerigi basariyla alindi! (%d byte)\n", total_received);
                printf("Dosya kaydedildi: %s\n", save_name);
            } else {
                printf("Hata: Dosya icerigi alinamadi.\n");
            }
            
            free(file_data); // Dinamik olarak ayrilan bellegi serbest birak
        } else {
            printf("Hafiza hatasi (malloc)!\n");
        }
    }
    else if (iResult == 0)
    {
        printf("Baglanti kapatildi.\n"); // Sunucu baglantiyi kapatti
    }
    else
    {
        printf("Hata! Gelen veri dinlenemedi. Hata kodu: %d",WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }
    
    // ADIM 13: TEMIZLIK - Dosya, soket ve Winsock kaynaklarini serbest birak
    fclose(file);
    closesocket(s);
    WSACleanup();
    
    getchar();          // Konsol kapanmasin diye tus bekle
    return 0;
}



