#include "Wasit.h"

namespace
{
JenisBola jenisNomor(int nomor)
{
    if (nomor == 0) return Putih;
    if (nomor == 8) return Hitam;
    return (nomor < 8) ? Polos : Belang;
}

std::string namaJenis(JenisBola j)
{
    if (j == Polos) return "polos (1-7)";
    if (j == Belang) return "belang (9-15)";
    return "bola 8";
}
}

Wasit::Wasit(Pemain* p1, Pemain* p2)
{
    pemain[0] = p1;
    pemain[1] = p2;
    mulai();
}

// Mengganti pasangan pemain, misalnya saat lawan diganti dari manusia ke komputer.
// Pertandingan perlu dimulai ulang setelahnya.
void Wasit::aturPemain(Pemain* p1, Pemain* p2)
{
    pemain[0] = p1;
    pemain[1] = p2;
}

void Wasit::mulai(int giliranAwal)
{
    giliran = (giliranAwal == 1) ? 1 : 0;
    jenisDitentukan = false;
    pukulanPembuka = true;
    pelanggaran = false;
    belakangGaris = false;
    juara = 0;
    keterangan = "";
    pemain[0]->aturUlang();
    pemain[1]->aturUlang();
}

int Wasit::sisaBola(JenisBola j, Bola* const bola[16]) const
{
    int n = 0;
    for (int i = 0; i < 16; i++)
    {
        if (bola[i]->getJenis() == j && !bola[i]->statusBola())
        {
            n++;
        }
    }
    return n;
}

void Wasit::gantiGiliran()
{
    giliran = 1 - giliran;
}

void Wasit::perbaruiSkor(Bola* const bola[16])
{
    // Skor adalah jumlah bola milik sendiri yang sudah masuk.
    if (jenisDitentukan)
    {
        for (int k = 0; k < 2; k++)
        {
            int target = 7 - sisaBola(pemain[k]->getJenisBola(), bola);
            pemain[k]->tambahSkor(target - pemain[k]->getSkor());
        }
    }
}

void Wasit::periksaPukulan(int sentuhanPertama, const std::vector<int>& bolaMasuk, Bola* const bola[16])
{
    Pemain* p = pemain[giliran];
    Pemain* lawan = pemain[1 - giliran];
    pelanggaran = false;
    keterangan = "";

    bool putihMasuk = false;
    bool delapanMasuk = false;
    for (size_t i = 0; i < bolaMasuk.size(); i++)
    {
        if (bolaMasuk[i] == 0) putihMasuk = true;
        if (bolaMasuk[i] == 8) delapanMasuk = true;
    }

    // Jumlah bola milik pemain yang masih di meja sebelum pukulan ini.
    int sisaSebelum = -1;
    if (jenisDitentukan)
    {
        sisaSebelum = sisaBola(p->getJenisBola(), bola);
        for (size_t i = 0; i < bolaMasuk.size(); i++)
        {
            if (jenisNomor(bolaMasuk[i]) == p->getJenisBola()) sisaSebelum++;
        }
    }

    // Pelanggaran.
    if (sentuhanPertama < 0)
    {
        pelanggaran = true;
        keterangan = "Pelanggaran: bola putih tidak menyentuh bola lain.";
    }
    else
    {
        JenisBola pertama = jenisNomor(sentuhanPertama);
        if (!jenisDitentukan && pertama == Hitam)
        {
            pelanggaran = true;
            keterangan = "Pelanggaran: bola 8 disentuh lebih dulu.";
        }
        else if (jenisDitentukan)
        {
            JenisBola sasaran = (sisaSebelum == 0) ? Hitam : p->getJenisBola();
            if (pertama != sasaran)
            {
                pelanggaran = true;
                keterangan = "Pelanggaran: bola pertama yang disentuh bukan " + namaJenis(sasaran) + ".";
            }
        }
    }
    if (putihMasuk)
    {
        pelanggaran = true;
        keterangan = "Pelanggaran: bola putih masuk lubang.";
    }

    // Lawan mendapat bola di tangan. Pelanggaran saat break membatasi penempatan
    // di belakang garis kepala, sesuai aturan 8-ball WPA.
    belakangGaris = pelanggaran && pukulanPembuka;

    // Bola 8 menentukan akhir pertandingan.
    if (delapanMasuk)
    {
        if (!pelanggaran && jenisDitentukan && sisaSebelum == 0)
        {
            juara = p;
            keterangan = p->getNama() + " memasukkan bola 8 dan menang.";
        }
        else
        {
            juara = lawan;
            keterangan = "Bola 8 masuk sebelum waktunya. " + lawan->getNama() + " menang.";
        }
        perbaruiSkor(bola);
        return;
    }

    // Pukulan pembuka (break): bola yang masuk tidak menentukan golongan dan meja
    // tetap terbuka. Pemukul boleh jalan lagi jika ada bola yang masuk tanpa
    // pelanggaran; golongan ditentukan oleh pemasukan sah pertama setelah break.
    if (pukulanPembuka)
    {
        pukulanPembuka = false;
        bool adaMasuk = false;
        for (size_t i = 0; i < bolaMasuk.size(); i++)
        {
            if (bolaMasuk[i] != 0 && bolaMasuk[i] != 8) adaMasuk = true;
        }
        if (!pelanggaran && adaMasuk)
        {
            keterangan = "Break: bola masuk, meja masih terbuka. " + p->getNama() + " jalan lagi.";
            return;
        }
        gantiGiliran();
        return;
    }

    // Pemasukan sah pertama menentukan jenis bola kedua pemain.
    if (!jenisDitentukan && !pelanggaran)
    {
        for (size_t i = 0; i < bolaMasuk.size(); i++)
        {
            JenisBola j = jenisNomor(bolaMasuk[i]);
            if (j == Polos || j == Belang)
            {
                p->aturJenisBola(j);
                lawan->aturJenisBola(j == Polos ? Belang : Polos);
                jenisDitentukan = true;
                keterangan = p->getNama() + " mendapat bola " + namaJenis(j) + ".";
                break;
            }
        }
    }

    perbaruiSkor(bola);

    // Pemain tetap bergiliran jika memasukkan bola miliknya tanpa pelanggaran.
    bool lanjut = false;
    if (!pelanggaran && jenisDitentukan)
    {
        for (size_t i = 0; i < bolaMasuk.size(); i++)
        {
            if (jenisNomor(bolaMasuk[i]) == p->getJenisBola()) lanjut = true;
        }
    }
    if (!lanjut)
    {
        gantiGiliran();
    }
}

Pemain* Wasit::getGiliran() const
{
    return pemain[giliran];
}

bool Wasit::adaPelanggaran() const
{
    return pelanggaran;
}

// Setelah pelanggaran, pemain berikutnya menaruh bola putih di mana saja (UC-04),
// kecuali pertandingan sudah berakhir.
bool Wasit::adaBolaDiTangan() const
{
    return pelanggaran && juara == 0;
}

bool Wasit::hanyaBelakangGaris() const
{
    return belakangGaris;
}

Pemain* Wasit::pemenang() const
{
    return juara;
}

std::string Wasit::getKeterangan() const
{
    return keterangan;
}
