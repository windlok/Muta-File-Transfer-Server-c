==============================================================
   MUTA FILE TRANSFER SERVER - KULLANIM KILAVUZU
==============================================================

Bu proje, C dili ile yazilmis bir TCP dosya transfer
uygulamasidir. Server, baglanan her client'a ayri bir
thread acarak ayni anda birden fazla istemciye dosya
gonderebilir (Multi-Thread mimarisi).

--------------------------------------------------------------
 GEREKSINIMLER
--------------------------------------------------------------

  - Windows isletim sistemi
  - GCC derleyici (MinGW)
  - Transfer edilecek dosya (varsayilan: logo.png)

--------------------------------------------------------------
 DERLEME
--------------------------------------------------------------

  Server derlemek icin:

    gcc server.c -o server.exe -lws2_32

  Client derlemek icin:

    gcc client.c -o client.exe -lws2_32

  Not: -lws2_32 bayragi Winsock kutuphanesini baglamak icin
  zorunludur.

--------------------------------------------------------------
 CALISTIRMA
--------------------------------------------------------------

  1. Oncelikle server'i calistirin:

       .\server.exe

     Server 8081 portunda dinlemeye baslar ve
     "[MAIN] Sunucu 8081 portunda dinliyor..." mesajini
     gosterir.

  2. Yeni bir terminal acin ve client'i calistirin:

       .\client.exe

     Client server'a baglanir, dosya adini alir, dosya
     boyutunu alir ve dosya icerigini indirir.

  3. Indirilen dosya ayni klasore "demo_" oneki ile kaydedilir.
     Ornek: logo.png -> demo_logo.png

--------------------------------------------------------------
 AKIS DIYAGRAMI
--------------------------------------------------------------

  SERVER                          CLIENT
    |                               |
    |  <--- TCP Baglantisi --->     |
    |                               |
    |  -- Dosya adi gonderi -->     |
    |                               |
    |  <-- "ok" onay mesaji ---     |
    |                               |
    |  -- Dosya boyutu (4B) -->     |
    |                               |
    |  -- Dosya icerigi ------>     |
    |                               |
    |  [Baglanti kapanir]           |
    |                               |

--------------------------------------------------------------
 DOSYA YAPISI
--------------------------------------------------------------

  server.c    - Sunucu kaynak kodu (multi-thread)
  client.c    - Istemci kaynak kodu
  logo.png    - Transfer edilecek ornek dosya
  logo.txt    - Transfer edilecek ornek metin dosyasi

--------------------------------------------------------------
 NOTLAR
--------------------------------------------------------------

  - Server ayni anda birden fazla client'a hizmet verebilir.
    Birden fazla terminal acip ayni anda client calistirabilirsiniz.

  - Farkli bir dosya gondermek icin server.c icindeki
    dosya_adi degiskenini degistirin:

      const char *dosya_adi = "baska_dosya.txt";

  - Varsayilan port: 8081
    Degistirmek icin hem server.c hem client.c icindeki
    htons(8081) satirini guncelleyin.

  - Client varsayilan olarak 127.0.0.1 (localhost) adresine
    baglanir. Uzak bir sunucuya baglanmak icin client.c
    icindeki IP adresini degistirin.

==============================================================
