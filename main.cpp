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

class armazena_imagem//guarda os dados do cubo na memória
{
    private:

    uint8_t cubo[8][8][8] = {}; //armazena os leds do cubo - {} serve para eles começarem todos desligados


    public:

    void limpar(); //posso usar img.limpar() para apagar todo o cubo
    void setLedCubo(int x, int y, int z, uint8_t brilho);
    uint8_t getLedCubo(int x, int y, int z);
    void somarLedCubo(int x, int y, int z, uint8_t brilho);
    const uint8_t* dados() const;//entrega o endereço dos 512 bytes, usado na hora de enviar pela serial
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
            if(x >= 0 && x < 8 && y >= 0 && y < 8 && z >= 0 && z < 8)//apenas posições que existem no cubo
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
                return cubo[x][y][z];//devolve o brilho atual do LED
            }
            return 0;
        }

        void armazena_imagem::somarLedCubo(int x, int y, int z, uint8_t brilho)
        {
            if (x >= 0 && x < 8 && y >= 0 && y < 8 && z >= 0 && z < 8)
            {
                int novoBrilho = cubo[x][y][z] + brilho;//usa int para a soma não estourar o limite do uint8_t

                if (novoBrilho > 15)
                {
                    novoBrilho = 15;
                }

                cubo[x][y][z] = novoBrilho;
            }
        }

        const uint8_t* armazena_imagem::dados() const
        {
            return &cubo[0][0][0];//endereço do primeiro LED, os 512 bytes estão em sequência na memória
        }


class cubo_pulsa//cria a animação do cubo
{
    private:

    int tamanho[6] = {2, 4, 6, 8, 6, 4};//lado do cubo aceso em cada quadro, cresce até 8 e volta a diminuir         -- posso mudar --
    uint8_t brilhoMax = 15;//brilho dos leds acessos


    public:

    int numQuadros();
    void setBrilhoMax (uint8_t J);

    void gerarQuadro(int quadro, armazena_imagem& img);
};

        int cubo_pulsa::numQuadros()
        {
            return 6;//a animação tem 6 quadros
        }

        void cubo_pulsa::setBrilhoMax(uint8_t J)
        {
            if(J > 15)
            {
                brilhoMax = 15;//garante que o brilho nunca passe do máximo do cubo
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

            //acende um cubo sólido de lado 'tam' começando no canto (0,0,0)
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

    HANDLE porta = INVALID_HANDLE_VALUE;//"ticket" da porta serial aberta (INVALID_HANDLE_VALUE = nenhuma aberta)

    // códigos dos comandos que o PC envia para o cubo
    const unsigned char SNC  = 0xD3; //comando para enviar um quadro para o cubo guardar
    const unsigned char ATX  = 0xD8; //comando para ativar/mostrar um quadro que já está guardado no cubo
    const unsigned char CLR  = 0xC3; //comando para apagar o cubo

    // códigos das respostas que o cubo devolve
    const unsigned char ACK  = 0x41;
    const unsigned char NAK  = 0x4E;
    const unsigned char MND  = 0x4D; 
    const unsigned char NID  = 0x49;
    const unsigned char TOUT = 0x44;

    bool enviar(const void* dados, DWORD tamanho);//escreve bytes na porta
    bool esperar(unsigned char esperado);


    public:

    ~controle_serial() { fechar(); } //destrutor

    bool abrirPortaSerial(const string& nomePorta);
    void fechar();

    bool enviarComando(const armazena_imagem& imagem, int indice);
    bool ativar(int indice);
    bool apagar();
};

        bool controle_serial::abrirPortaSerial(const string& nomePorta)
        {
            string caminhoPorta = "\\\\.\\" + nomePorta;//forma "\\.\COM3": funciona para qualquer COM, até COM10 ou mais

            porta = CreateFileA(caminhoPorta.c_str(), GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL); //abre a porta serial de comunicação

            if (porta == INVALID_HANDLE_VALUE)
            {
                cout << "Erro ao abrir a porta serial!" << endl;
                return false;//ticket inválido
            }

            //configura a porta com os parâmetros que o cubo espera
            DCB cfg = {};
            cfg.DCBlength = sizeof(DCB);
            GetCommState(porta, &cfg);//pega a configuração atual para só alterar o necessário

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
            t.ReadTotalTimeoutConstant  = 1000;//se o cubo não responder em 1 segundo, a leitura desiste (timeout)
            t.WriteTotalTimeoutConstant = 1000;
            SetCommTimeouts(porta, &t);

            PurgeComm(porta, PURGE_RXCLEAR | PURGE_TXCLEAR);//limpa lixo que ficou nos buffers da porta
            return true;
        }

        void controle_serial::fechar()
        {
            if (porta != INVALID_HANDLE_VALUE)//fecha se tiver porta aberta
            {
                CloseHandle(porta);
                porta = INVALID_HANDLE_VALUE;
            }
        }

        bool controle_serial::enviar(const void* dados, DWORD tamanho)
        {
            DWORD enviados = 0;
            return WriteFile(porta, dados, tamanho, &enviados, NULL) && enviados == tamanho;//só dá certo se TODOS os bytes foram enviados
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

            // conversa em 4 passos com o cubo: se qualquer um falhar, para e retorna false
            if (!enviar(cmd, 2))
            {
                return false;//SNC + CID
            }
            if (!esperar(MND))
            {
                return false;//cubo diz "pode mandar"
            }
            if (!enviar(imagem.dados(), 512))
            {
                return false; //512 bytes
            }
            return esperar(ACK); //cubo confirma
        }

        bool controle_serial::ativar(int indice)
        {
            unsigned char cmd[2] = { ATX, (unsigned char)(0x80 | indice) };//pede para o cubo mostrar o quadro de número 'indice'
            return enviar(cmd, 2) && esperar(ACK);
        }

        bool controle_serial::apagar()
        {
            unsigned char cmd[2] = { CLR, CLR };
            return enviar(cmd, 2) && esperar(ACK);
        }


class anima//junta as outras classes, usa o efeito do cubo_pulsa e envia pelo controle_serial
{
    private:

    controle_serial serial;
    cubo_pulsa efeito;
    int quadrosCarregados = 0;//quantos quadros já foram enviados com sucesso para o cubo
    int pausa = 500;//tempo em milissegundos que cada quadro fica aceso                               -- posso mudar --
    int quadroAtual = 0;//qual quadro vai ser mostrado na próxima vez (0 a 5)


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
            return serial.abrirPortaSerial(nome);//só repassa o pedido para a serial
        }

        void anima::setBrilhoMAX (uint8_t b)
        {
            efeito.setBrilhoMax(b);//muda o brilho usado para desenhar os próximos quadros
        }

        void anima::tempoPausa(int milisegundo)
        {
            pausa = milisegundo;//muda a velocidade da animação
        }

        void anima::encerra()
        {
            serial.apagar();
            serial.fechar();
        }

        bool anima::carregar()
        {
            armazena_imagem img;//uma imagem só, reaproveitada para desenhar cada quadro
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
            serial.ativar(quadroAtual);//faz o cubo mostrar a imagem já salva
            Sleep(pausa);//faz ele ficar esse tempo esperando
            quadroAtual = (quadroAtual + 1) % quadrosCarregados;//avança para o próximo e, depois do último, volta para o 0
        }

        void anima::parar()
        {
            serial.apagar();//apaga o cubo
            quadroAtual = 0;//inicia a proxima vez na imagem 0 (2x2x2)
        }


class aplica//parte da aplicação, conversa com o usuário e decide as animações
{
    private:

    anima animador;//objeto que controla a animação


    public:

    void executar();//roda o programa inteiro
};

        void aplica::executar()
        {
            string porta;
            bool rodando = false;//ve se a animação está ligada ou desligada
            char tecla = 0;

            cout << "Digite a porta serial(ex:COM3): ";
            cin >> porta;

            if (!animador.abrePorta(porta) || !animador.carregar())// tenta abrir a porta e enviar os quadros
            {
                return;
            }

            cout << "K liga/desliga a animacao -- ESC fecha o programa." << endl;

            while (tecla != 27)//repete até apertar ESC (ASCII 27)
            {
                if (_kbhit())//verifica se alguma tecla do teclado foi acionada
                {
                    tecla = _getch();//serve para ler a tecla acionada antes do enter

                    if (tecla == 'k' || tecla == 'K')// aceita k e K
                    {
                        rodando = !rodando;//liga vira desliga, desliga vira liga

                        if (!rodando)
                        {
                            animador.parar();//apaga o cubo
                        }
                    }
                }

                if (rodando)
                {
                    animador.proximoQuadro();//um quadro por volta do laço
                }
                else
                {
                    Sleep(50);//tempo que espera em cada animação do cubo
                }
            }

            animador.encerra();//apaga o cubo e fecha a porta
        }


int main()//o programa inicia chamando o método executar da classe aplica
{
    aplica app;
    app.executar();
    return 0;
}