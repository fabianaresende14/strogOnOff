#include <stdio.h>
#include <string.h>
#include <math.h>

#define MaxLeituras 20
#define MinSensor 0
#define MaxSensor 1023
#define MinTemperatura -10
#define MaxTemperatura 190
#define MaxSensores 10

// Estrutura para guardar a calibração dos sensores contendo o nome, ganho e desvio
struct InfoSensor {
    char nome[20];
    double ganho;
    double desvio;
    double temp_min;
    double temp_max;
};

// Estrutura para guardar todos os dados de cada leitura registada
struct leitura {
    char sensor[20];
    int instante;
    double valor_sensor;
    double temperatura;
};

// Protótipos das funções
int encontrar_sensor(char sensorLido[], struct InfoSensor sensores[], int SensorNo);
double calcular_temperatura(double SensorValue, struct InfoSensor sensores);
int temperatura_valida(double temperatura, struct InfoSensor sensor);
int validacao_sensor(double SensorValue);
double calcular_minimo(int SensorCount, double TempSensor[SensorCount]);
double calcular_maximo(int SensorCount, double TempSensor[SensorCount]);
double calcular_media(int SensorCount, double TempSensor[SensorCount]);
double calcular_desviopadrao(int SensorCount, double TempSensor[SensorCount], double media);
void apresentar_estatisticas(int valoresLidos, struct leitura leituras[], struct InfoSensor sensores[], int SensorNo);
int linha_duplicada(const char SensorLido[], int InstanteLido, const struct leitura leituras[], int valoresLidos);
int calcular_Indminimo(int SensorCount, double TempSensor[SensorCount]);
int calcular_Indmaximo(int SensorCount, double TempSensor[SensorCount]);

int main(int argc, char *argv[]) {
    int QuantSensores;
    // Dados de calibração dos sensores
    struct InfoSensor sensores[MaxSensores];
    struct leitura leituras[MaxLeituras];
    int valoresLidos = 0;   // Apenas leituras válidas (guardadas no array e usadas nas estatísticas)
    int total_contadas = 0; // Leituras válidas + "Valor fora da gama" (conta para o limite MaxLeituras)
    char linha[100];

    FILE *fp = fopen("sensores.csv", "r");
    if (fp == NULL) {
        fprintf(stderr, "Aviso: ficheiro sensores.csv inexistente\n");
        return 1;
    }

    if (fgets(linha, sizeof(linha), fp) == NULL) {
        fprintf(stderr, "Aviso: ficheiro sem dados\n");
        fclose(fp);
        return 1;
    }

    linha[strcspn(linha, "\r\n")] = '\0';

    if (strcmp(linha, "Nome,ganho,desvio,tMin,tMax") != 0) {
        fprintf(stderr, "Erro: Cabeçalho inválido\n");
        fclose(fp);
        return 1;
    }

    int contador = 0;

    while (fgets(linha, sizeof(linha), fp) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '\0') {
            continue; // Ignora linhas vazias
        }

        if (contador >= MaxSensores) {
            continue; // Ignora sensores para além do 10.º
        }

        char extra;
        if (sscanf(linha, " %19[^,],%lf,%lf,%lf,%lf %c",
                   sensores[contador].nome,
                   &sensores[contador].ganho,
                   &sensores[contador].desvio,
                   &sensores[contador].temp_min,
                   &sensores[contador].temp_max,
                   &extra) == 5) {
            // Remove eventuais espaços no fim do nome
            size_t len = strlen(sensores[contador].nome);
            while (len > 0 && (sensores[contador].nome[len - 1] == ' ' || sensores[contador].nome[len - 1] == '\t')) {
                sensores[contador].nome[--len] = '\0';
            }
            if (sensores[contador].nome[0] != '\0' && sensores[contador].temp_min <= sensores[contador].temp_max) {
                contador++;
            } else {
                fprintf(stderr, "Aviso: linha mal formatada em sensores.csv descartada\n");
            }
        } else {
            fprintf(stderr, "Aviso: linha mal formatada em sensores.csv descartada\n");
        }
    }

    fclose(fp);
    QuantSensores = contador;

    if (QuantSensores == 0) {
        fprintf(stderr, "Aviso: nenhum sensor válido encontrado\n");
        return 1;
    }

    FILE *fp2 = NULL;
    char ficheiro[100];

    // Se foi passado um ficheiro na linha de comando, tenta abri-lo (ignora argumentos seguintes)
    if (argc >= 2) {
        fp2 = fopen(argv[1], "r");
    }

    // Se não foi indicado na linha de comando ou não existe, pede ao utilizador
    while (fp2 == NULL) {
        printf("Nome do ficheiro de dados: ");
        if (scanf("%99s", ficheiro) != 1) {
            return 1;
        }

        fp2 = fopen(ficheiro, "r");

        if (fp2 == NULL) {
            printf("Ficheiro não encontrado\n");
        }
    }

    if (fgets(linha, sizeof(linha), fp2) == NULL) {
        fclose(fp2);
        return 1;
    }

    linha[strcspn(linha, "\r\n")] = '\0';

    if (strcmp(linha, "sensor,instante,valor") != 0) {
        fprintf(stderr, "Erro: Cabeçalho inválido\n");
        fclose(fp2);
        return 1;
    }

    while (total_contadas < MaxLeituras) {
        if (fgets(linha, sizeof(linha), fp2) == NULL) {
            break; // Termina ao chegar ao EOF sem repetir a última leitura
        }

        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '\0') {
            continue; // Ignora linhas em branco
        }

        if (strcmp(linha, "FIM") == 0) {
            break; // Termina imediatamente e ignora linhas após FIM
        }

        char sensor_lido[20];
        int instante_lido;
        double SensorValue;
        char extra;

        int campos = sscanf(linha, "%19[^,],%d,%lf%c", sensor_lido, &instante_lido, &SensorValue, &extra);

        if (campos < 1) {
            printf("Linha inválida\n");
            continue;
        }

        // 1. Verificar primeiro se o sensor existe
        int indice_sensor = encontrar_sensor(sensor_lido, sensores, QuantSensores);
        if (indice_sensor == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        // 2. Validar formato da linha (3 campos sem lixo extra)
        if (campos != 3) {
            printf("Linha inválida\n");
            continue;
        }

        // 3. Validar o valor bruto do sensor
        if (validacao_sensor(SensorValue)) {
            printf("Linha inválida\n");
            continue;
        }

        // 4. Verificar se a linha é duplicada
        if (linha_duplicada(sensor_lido, instante_lido, leituras, valoresLidos)) {
            printf("Linha duplicada\n");
            continue;
        }

        // 5. Calcular e validar a temperatura
        double temperatura = calcular_temperatura(SensorValue, sensores[indice_sensor]);

        if (temperatura_valida(temperatura, sensores[indice_sensor])) {
            printf("[%s]: %.2f (t=%d)\n", sensor_lido, temperatura, instante_lido);

            // Guardar apenas leituras válidas na struct de leituras
            strcpy(leituras[valoresLidos].sensor, sensor_lido);
            leituras[valoresLidos].instante = instante_lido;
            leituras[valoresLidos].valor_sensor = SensorValue;
            leituras[valoresLidos].temperatura = temperatura;
            valoresLidos++;
            total_contadas++;
        } else {
            printf("Valor fora da gama\n");
            total_contadas++;
        }
    }

    fclose(fp2);

    if (valoresLidos > 0) {
        apresentar_estatisticas(valoresLidos, leituras, sensores, QuantSensores);
    }

    return 0;
}

// Procura o nome do sensor na lista de configurações e devolve o índice (ou -1 se não existir)
int encontrar_sensor(char sensor_lido[], struct InfoSensor sensores[], int SensorNo) {
    for (int i = 0; i < SensorNo; i++) {
        if (strcmp(sensor_lido, sensores[i].nome) == 0) {
            return i;
        }
    }
    return -1;
}

// Calcula a temperatura usando o ganho e desvio específicos do sensor
double calcular_temperatura(double SensorValue, struct InfoSensor sensores) {
    return ((sensores.ganho * SensorValue) / 1023.0) + sensores.desvio;
}

// Condição para a temperatura estar dentro dos valores máximos e mínimos permitidos
int temperatura_valida(double temperatura, struct InfoSensor sensor) {
    return temperatura >= sensor.temp_min && temperatura <= sensor.temp_max;
}

// Condição para verificar se o valor do sensor é inválido
int validacao_sensor(double SensorValue) {
    return SensorValue < MinSensor || SensorValue > MaxSensor;
}

double calcular_minimo(int SensorCount, double TempSensor[SensorCount]) {
    double minimo = TempSensor[0];
    for (int i = 0; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
        }
    }
    return minimo;
}

double calcular_maximo(int SensorCount, double TempSensor[SensorCount]) {
    double maximo = TempSensor[0];
    for (int i = 0; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
        }
    }
    return maximo;
}

int calcular_Indminimo(int SensorCount, double TempSensor[SensorCount]) {
    double minimo = TempSensor[0];
    int Indminimo = 0;
    for (int i = 0; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
            Indminimo = i;
        }
    }
    return Indminimo;
}

int calcular_Indmaximo(int SensorCount, double TempSensor[SensorCount]) {
    double maximo = TempSensor[0];
    int Indmaximo = 0;
    for (int i = 0; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
            Indmaximo = i;
        }
    }
    return Indmaximo;
}

double calcular_media(int SensorCount, double TempSensor[SensorCount]) {
    double soma = 0;
    for (int i = 0; i < SensorCount; i++) {
        soma += TempSensor[i];
    }
    return soma / SensorCount;
}

double calcular_desviopadrao(int SensorCount, double TempSensor[SensorCount], double media) {
    double soma_quadrados = 0;
    for (int i = 0; i < SensorCount; i++) {
        soma_quadrados += (TempSensor[i] - media) * (TempSensor[i] - media);
    }
    return sqrt(soma_quadrados / SensorCount);
}

void apresentar_estatisticas(int valoresLidos, struct leitura leituras[], struct InfoSensor sensores[], int SensorNo) {
    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");
    for (int i = 0; i < valoresLidos; i++) {
        printf("%s %d: %3.0f -> %6.2f\n",
               leituras[i].sensor, leituras[i].instante, leituras[i].valor_sensor, leituras[i].temperatura);
    }

    // Para cada sensor conhecido, agrupa as suas temperaturas e calcula as estatísticas
    for (int s = 0; s < SensorNo; s++) {
        double TempSensor[MaxLeituras];
        int InstSensor[MaxLeituras];
        int SensorCount = 0;

        for (int i = 0; i < valoresLidos; i++) {
            if (strcmp(leituras[i].sensor, sensores[s].nome) == 0) {
                TempSensor[SensorCount] = leituras[i].temperatura;
                InstSensor[SensorCount] = leituras[i].instante;
                SensorCount++;
            }
        }

        // Só apresenta estatísticas se o sensor tiver pelo menos 1 leitura
        if (SensorCount > 0) {
            double minimo = calcular_minimo(SensorCount, TempSensor);
            double maximo = calcular_maximo(SensorCount, TempSensor);
            double media = calcular_media(SensorCount, TempSensor);
            double desvio_padrao = calcular_desviopadrao(SensorCount, TempSensor, media);
            int IndMax = calcular_Indmaximo(SensorCount, TempSensor);
            int IndMin = calcular_Indminimo(SensorCount, TempSensor);

            printf("\nSensor %s\n", sensores[s].nome);
            printf("Número de valores lidos: %d\n", SensorCount);
            printf("Temperatura mínima:    %6.2f | Instante: %d\n", minimo, InstSensor[IndMin]);
            printf("Temperatura máxima:    %6.2f | Instante: %d\n", maximo, InstSensor[IndMax]);
            printf("Temperatura média:     %6.2f\n", media);
            printf("Desvio-padrão:         %6.2f\n", desvio_padrao);
        }
    }
}

int linha_duplicada(const char SensorLido[], int InstanteLido, const struct leitura leituras[], int valoresLidos) {
    for (int i = 0; i < valoresLidos; i++) {
        if (strcmp(leituras[i].sensor, SensorLido) == 0 && leituras[i].instante == InstanteLido) {
            return 1;
        }
    }
    return 0;
}
