#include <iostream>
#include <fstream>
#include <string>
#include <clocale>
#include <cctype>    // usado para completar o nome da porta
#include <windows.h>
#include <stdint.h> // para poder utilizar o 'uint8_t' cubo[8][8][8]
#include <cmath>
#include <algorithm>
#include <conio.h>

using namespace std;

class armazena_imagem
{
    private:

    uint8_t cubo[8][8][8] = {}; //armazena os leds do cubo - {} serve para eles começarem todos desligados


    public:

    void limpar(); //posso usar img.limpar() para apagar todo o cubo
    void setLedCubo(int x, int y, int z, uint8_t brilho);
    uint8_t getLedCubo(int x, int y, int z);
    void somarLedCubo(int x, int y, int z, uint8_t brilho);
    const uint8_t* dados() const;
};

        void armazena_imagem::limpar()
        {
            for(int a = 0; a < 8; a++) 
            {
                for(int b = 0; b < 8; b++)
                {
                    for(int c = 0; c < 8; c++)
                    {
                        cubo[a][b][c] = 0;
                    }
                }
            }
        }

        void armazena_imagem::setLedCubo(int x, int y, int z, uint8_t brilho)
        {
            if(x >= 0 && x < 8 && y >= 0 && y < 8 && z >= 0 && z < 8)
            {
                if(brilho > 15)
                {
                    brilho = 15;
                }

                cubo[x][y][z] = brilho;
            }
        }

        uint8_t armazena_imagem::getLedCubo(int x, int y, int z)
        {
            if (x >= 0 && x < 8 && y >= 0 && y < 8 && z >= 0 && z < 8)
            {
                return cubo[x][y][z];  //cubo[x][y][z]; /////////////////////////////////////////////////////////////////
            }

            return 0;
        }

        ///////////////////////////////////////////////////////////////////////////////////
        void armazena_imagem::somarLedCubo(int x, int y, int z, uint8_t brilho)
        {
            if (x >= 0 && x < 8 && y >= 0 && y < 8 && z >= 0 && z < 8)
            {
                int novoBrilho = cubo[x][y][z] + brilho;

                if (novoBrilho > 15)
                {
                    novoBrilho = 15;
                }

                cubo[x][y][z] = novoBrilho;
            }
        }
        /////////////////////////////////////////////////////////////////////////////////// repensar isso

        const uint8_t* armazena_imagem::dados() const
        {
            return &cubo[0][0][0];
        }


class cubo_pulsa
{
    private:

    int tamanho[6] = {2, 4, 6, 8, 6, 4};
    uint8_t brilhoMax = 15;


    public:

    int numQuadros();
    void setBrilhoMax (uint8_t J);

    void gerarQuadro(int quadro, armazena_imagem& img);
};

        int cubo_pulsa::numQuadros()
        {
            return 6;
        }

        void cubo_pulsa::setBrilhoMax(uint8_t J)
        {
            if(J > 15)
            {
                brilhoMax = 15;
            }
            else
            {
                brilhoMax = J;
            }
        }

        void cubo_pulsa::gerarQuadro(int quadro, armazena_imagem& img) //Referencio a classe armazena_imagem com o img
        {
            int tam = tamanho[quadro];
            img.limpar(); //apaga todos os leds, reseta o cubo

            for(int x = 0; x < tam; x++)
            {
                for(int y = 0; y < tam; y++)
                {
                    for(int z = 0; z < tam; z++)
                    {
                        img.setLedCubo(x, y, z, brilhoMax);
                    }
                }
            }
        }


//trabalha com a comunicação serial entre o cubo e o código
class controle_serial
{
private:

    HANDLE porta = INVALID_HANDLE_VALUE;

    const unsigned char SNC  = 0xD3;
    const unsigned char ATX  = 0xD8;
    const unsigned char CLR  = 0xC3;

    const unsigned char ACK  = 0x41;
    const unsigned char NAK  = 0x4E;
    const unsigned char MND  = 0x4D;
    const unsigned char NID  = 0x49;
    const unsigned char TOUT = 0x44;

    bool enviar(const void* dados, DWORD tamanho);
    bool esperar(unsigned char esperado);


public:

    ~controle_serial() { fechar(); }

    bool abrirPortaSerial(const string& nomePorta);
    void fechar();

    bool enviarComando(const armazena_imagem& imagem, int indice);
    bool ativar(int indice);
    bool apagar();
};

        bool controle_serial::abrirPortaSerial(const string& nomePorta)
        {
            string caminhoPorta = "\\\\.\\" + nomePorta;

            porta = CreateFileA(caminhoPorta.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL); //abre a porta serial de comunicação

            if (porta == INVALID_HANDLE_VALUE)
            {
                cout << "Erro ao abrir a porta serial!" << endl;
                return false;//ticket inválido
            }

            DCB cfg = {};
            cfg.DCBlength = sizeof(DCB);
            GetCommState(porta, &cfg);

            cfg.BaudRate = 115200;
            cfg.ByteSize = 8;
            cfg.Parity   = EVENPARITY;
            cfg.fParity  = TRUE;
            cfg.StopBits = ONESTOPBIT;

            if (!SetCommState(porta, &cfg))
            {
                cout << "Erro ao configurar a porta!" << endl;
                fechar();
                return false;
            }

            COMMTIMEOUTS t = {};
            t.ReadTotalTimeoutConstant  = 1000;
            t.WriteTotalTimeoutConstant = 1000;
            SetCommTimeouts(porta, &t);

            PurgeComm(porta, PURGE_RXCLEAR | PURGE_TXCLEAR);
            return true;
        }

        void controle_serial::fechar()
        {
            if (porta != INVALID_HANDLE_VALUE)
            {
                CloseHandle(porta);
                porta = INVALID_HANDLE_VALUE;
            }
        }

        bool controle_serial::enviar(const void* dados, DWORD tamanho)
        {
            DWORD enviados = 0;
            return WriteFile(porta, dados, tamanho, &enviados, NULL) && enviados == tamanho;
        }

        bool controle_serial::esperar(unsigned char esperado)
        {
            unsigned char resp = 0;
            DWORD lidos = 0;

            if (!ReadFile(porta, &resp, 1, &lidos, NULL) || lidos != 1)
            {
                cout << "Cubo nao respondeu (timeout)." << endl;
                return false;
            }
            if (resp != esperado)
            {
                cout << "Resposta inesperada: 0x" << hex << (int)resp << dec << endl;
                return false;
            }

            return true;
        }

        bool controle_serial::enviarComando(const armazena_imagem& imagem, int indice)
        {
            unsigned char cmd[2] = { SNC, (unsigned char)(0x80 | indice) };

            if (!enviar(cmd, 2))
            {
                return false;   // 1) SNC + CID
            }
            if (!esperar(MND))
            {
                return false;   // 2) cubo diz "pode mandar"
            }
            if (!enviar(imagem.dados(), 512))
            {
                return false; // 3) 512 bytes
            }
            return esperar(ACK); // 4) cubo confirma
        }

        bool controle_serial::ativar(int indice)
        {
            unsigned char cmd[2] = { ATX, (unsigned char)(0x80 | indice) };
            return enviar(cmd, 2) && esperar(ACK);
        }

        bool controle_serial::apagar()
        {
            unsigned char cmd[2] = { CLR, CLR };
            return enviar(cmd, 2) && esperar(ACK);
        }


class anima
{
    private:

    controle_serial serial;
    cubo_pulsa efeito;
    int quadrosCarregados = 0;
    int pausa = 500;
    int quadroAtual = 0;


    public:

    bool abrePorta (const string& nome);
    void setBrilhoMAX (uint8_t b);
    void tempoPausa(int milisegundos);
    void encerra();

    bool carregar();
    void proximoQuadro();
    void parar();
};

        bool anima::abrePorta(const string& nome)
        {
            return serial.abrirPortaSerial(nome);
        }

        void anima::setBrilhoMAX (uint8_t b)
        {
            efeito.setBrilhoMax(b);
        }

        void anima::tempoPausa(int milisegundo)
        {
            pausa = milisegundo;
        }

        void anima::encerra()
        {
            serial.apagar();
            serial.fechar();
        }

        bool anima::carregar()
        {
            armazena_imagem img;
            quadrosCarregados = 0;

            for(int i = 0; i < efeito.numQuadros(); i++)
            {
                efeito.gerarQuadro(i, img);
                if (!serial.enviarComando(img, i))
                {
                    cout << "Falha ao enviar o quadro " << i << endl;
                    return false;
                }
                quadrosCarregados++;
            }

            return true;
        }

        void anima::proximoQuadro()
        {
            serial.ativar(quadroAtual);
            Sleep(pausa);
            quadroAtual = (quadroAtual + 1) % quadrosCarregados;

            /*
            for (int repeticao = 0; repeticao < 5; repeticao++)   // repete 5 vezes
            {
                for (int i = 0; i < quadrosCarregados; i++)
                {
                    serial.ativar(i);
                    Sleep(pausa);
                }
            }

            serial.apagar();
            */
        }

        void anima::parar()
        {
            serial.apagar();
            quadroAtual = 0;
        }



class aplica
{
    private:

    anima animador;


    public:

    void executar();
};

        void aplica::executar()
        {
            string porta;
            bool rodando = false;
            char tecla = 0;


            cout << "Digite a porta serial(ex:COM3):" << endl;
            cin >> porta;

            if (!animador.abrePorta(porta) || !animador.carregar())
            {
                return;
            }

            cout << "K liga/desliga a animacao. ESC sai." << endl;

            // 2) repete até apertar ESC (código 27)
            while (tecla != 27)
            {
                if (_kbhit())                      // apertaram alguma tecla?
                {
                    tecla = _getch();              // qual foi?

                    if (tolower(tecla) == 'k')     // aceita 'k' e 'K'
                    {
                        rodando = !rodando;        // liga vira desliga, desliga vira liga

                        if (!rodando)
                        {
                            animador.parar();      // apaga o cubo
                        }
                    }
                }

                if (rodando)
                {
                    animador.proximoQuadro();   // um quadro por volta do laço
                }
                else
                {
                    Sleep(50);                     // descansa um pouco enquanto parado
                }
            }

            // 3) apaga o cubo e fecha a porta
            animador.encerra();
        }



//por enquanto no main está apenas um teste da classe armazena_imagem
int main()
{
    aplica app;
    app.executar();
    return 0;

    /*
    armazena_imagem img;
    controle_serial serial;

    if (!serial.abrirPortaSerial("COM3"))   // troque pela sua porta
    {
        return 1;
    }

    img.setLedCubo(0, 0, 0, 15);            // 1 LED aceso

    if (serial.enviarComando(img, 0) && serial.ativar(0))
    {
        cout << "LED aceso!" << endl;
    }
    

    Sleep(3000);
    serial.apagar();
    return 0;
    */
    /*
    armazena_imagem imagem;

    imagem.setLedCubo(3, 3, 3, 15);
    imagem.setLedCubo(3, 3, 4, 10);
    imagem.setLedCubo(3, 4, 3, 5);

    cout << "LED 1: " << (int)imagem.getLedCubo(3, 3, 3) << endl;
    cout << "LED 2: " << (int)imagem.getLedCubo(3, 3, 4) << endl;
    cout << "LED 3: " << (int)imagem.getLedCubo(3, 4, 3) << endl;

    imagem.somarLedCubo(3, 3, 3, 5);

    cout << "\nDepois de somar brilho: " << (int)imagem.getLedCubo(3, 3, 3) << endl;

    imagem.limpar();

    cout << "\nDepois de limpar: " << (int)imagem.getLedCubo(3, 3, 3) << endl;
    */

    return 0;
}
