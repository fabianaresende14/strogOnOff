#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#define MinSensor 0
#define MaxSensor 1023
#define MinTemperatura -10
#define MaxTemperatura 190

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
int encontrar_sensor(const char sensorLido[], const struct InfoSensor sensores[], int SensorNo);
double calcular_temperatura(double SensorValue, struct InfoSensor sensores);
int temperatura_valida(double temperatura, struct InfoSensor sensor);
int validacao_sensor(double SensorValue);
double calcular_minimo(int SensorCount, const double TempSensor[]);
double calcular_maximo(int SensorCount, const double TempSensor[]);
double calcular_media(int SensorCount, const double TempSensor[]);
double calcular_desviopadrao(int SensorCount, const double TempSensor[], double media);
void apresentar_estatisticas(int valoresLidos, const struct leitura leituras[], const struct InfoSensor sensores[], int SensorNo);
int linha_duplicada(const char SensorLido[], int InstanteLido, const struct leitura leituras[], int valoresLidos);
int calcular_Indminimo(int SensorCount, const double TempSensor[]);
int calcular_Indmaximo(int SensorCount, const double TempSensor[]);
int capacidade(int capacidadesensor);

int main(int argc, char *argv[]) {
    int QuantSensores;
    int capacidadesensores = 0;
    // Dados de calibração dos sensores
    struct InfoSensor *sensores = NULL;

    struct leitura *leituras = NULL;
    int capacidadeleituras = 0;
    int valoresLidos = 0;
    char linha[100];

    FILE *fp = fopen("sensores.csv", "r");
    if (fp == NULL) {
        fprintf(stderr, "Erro: não foi possível abrir o ficheiro\n");
        return 1;
    }

    if (fgets(linha, sizeof(linha), fp) == NULL) {
        fprintf(stderr, "Ficheiro sem dados\n");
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

        struct InfoSensor temp_sensor;
        char extra;
        if (sscanf(linha, " %19[^,],%lf,%lf,%lf,%lf %c",
                   temp_sensor.nome,
                   &temp_sensor.ganho,
                   &temp_sensor.desvio,
                   &temp_sensor.temp_min,
                   &temp_sensor.temp_max,
                   &extra) == 5) {
            // Remove eventuais espaços no fim do nome
            size_t len = strlen(temp_sensor.nome);
            while (len > 0 && (temp_sensor.nome[len - 1] == ' ' || temp_sensor.nome[len - 1] == '\t')) {
                temp_sensor.nome[--len] = '\0';
            }

            if (temp_sensor.nome[0] != '\0' && temp_sensor.temp_min <= temp_sensor.temp_max) {
                if (contador >= capacidadesensores) {
                    int nsensores = capacidade(capacidadesensores);
                    struct InfoSensor *temp = realloc(sensores, (size_t)nsensores * sizeof(*sensores));
                    if (temp == NULL) {
                        fprintf(stderr, "Erro, falha na alocação de memória\n");
                        free(sensores);
                        fclose(fp);
                        return 1;
                    }
                    sensores = temp;
                    capacidadesensores = nsensores;
                }

                sensores[contador] = temp_sensor;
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
        free(sensores);
        return 1;
    }

    FILE *fp2 = NULL;
    char ficheiro[100];

    if (argc >= 2) {
        fp2 = fopen(argv[1], "r");
    }

    while (fp2 == NULL) {
        printf("Nome do ficheiro de dados: ");
        if (scanf("%99s", ficheiro) != 1) {
            free(sensores);
            return 1;
        }

        fp2 = fopen(ficheiro, "r");

        if (fp2 == NULL) {
            printf("Ficheiro não encontrado\n");
        }
    }

    if (fgets(linha, sizeof(linha), fp2) == NULL) {
        fclose(fp2);
        free(sensores);
        return 1;
    }

    linha[strcspn(linha, "\r\n")] = '\0';

    if (strcmp(linha, "sensor,instante,valor") != 0) {
        fprintf(stderr, "Erro: Cabeçalho inválido\n");
        fclose(fp2);
        free(sensores);
        return 1;
    }

    while (1) { // Deixa de haver limite de leituras, processa até encontrar "FIM" ou EOF
        if (fgets(linha, sizeof(linha), fp2) == NULL) {
            break;
        }

        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '\0') {
            continue;
        }

        if (strcmp(linha, "FIM") == 0) {
            break;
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
            if (valoresLidos >= capacidadeleituras) { // Se o número de leituras lidas atingir a capacidade atual, aumenta a capacidade
                int nleituras = capacidade(capacidadeleituras);
                struct leitura *temp = realloc(leituras, (size_t)nleituras * sizeof(*leituras)); // Aloca mais memória para leituras
                if (temp == NULL) {
                    fprintf(stderr, "Aviso: falta de memória ao guardar leituras\n");
                    break;
                }
                leituras = temp;
                capacidadeleituras = nleituras;
            }

            printf("[%s]: %.2f (t=%d)\n", sensor_lido, temperatura, instante_lido);

            strcpy(leituras[valoresLidos].sensor, sensor_lido);
            leituras[valoresLidos].instante = instante_lido;
            leituras[valoresLidos].valor_sensor = SensorValue;
            leituras[valoresLidos].temperatura = temperatura;
            valoresLidos++;
        } else {
            printf("Valor fora da gama\n");
        }
    }

    fclose(fp2);

    if (valoresLidos > 0) {
        apresentar_estatisticas(valoresLidos, leituras, sensores, QuantSensores);
    }

    free(leituras);
    free(sensores);
    return 0;
}

int encontrar_sensor(const char sensor_lido[], const struct InfoSensor sensores[], int SensorNo) {
    for (int i = 0; i < SensorNo; i++) {
        if (strcmp(sensor_lido, sensores[i].nome) == 0) {
            return i;
        }
    }
    return -1;
}

double calcular_temperatura(double SensorValue, struct InfoSensor sensores) {
    return ((sensores.ganho * SensorValue) / 1023.0) + sensores.desvio;
}

int temperatura_valida(double temperatura, struct InfoSensor sensor) {
    return temperatura >= sensor.temp_min && temperatura <= sensor.temp_max;
}

int validacao_sensor(double SensorValue) {
    if (SensorValue < MinSensor || SensorValue > MaxSensor) {
        return 1;
    }
    return floor(SensorValue) != SensorValue;
}

double calcular_minimo(int SensorCount, const double TempSensor[]) {
    if (SensorCount <= 0) return 0.0;
    double minimo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
        }
    }
    return minimo;
}

double calcular_maximo(int SensorCount, const double TempSensor[]) {
    if (SensorCount <= 0) return 0.0;
    double maximo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
        }
    }
    return maximo;
}

int calcular_Indminimo(int SensorCount, const double TempSensor[]) {
    if (SensorCount <= 0) return -1;
    double minimo = TempSensor[0];
    int Indminimo = 0;
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
            Indminimo = i;
        }
    }
    return Indminimo;
}

int calcular_Indmaximo(int SensorCount, const double TempSensor[]) {
    if (SensorCount <= 0) return -1;
    double maximo = TempSensor[0];
    int Indmaximo = 0;
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
            Indmaximo = i;
        }
    }
    return Indmaximo;
}

double calcular_media(int SensorCount, const double TempSensor[]) {
    double soma = 0;
    for (int i = 0; i < SensorCount; i++) {
        soma += TempSensor[i];
    }
    return soma / SensorCount;
}

double calcular_desviopadrao(int SensorCount, const double TempSensor[], double media) {
    double soma_quadrados = 0;
    for (int i = 0; i < SensorCount; i++) {
        soma_quadrados += (TempSensor[i] - media) * (TempSensor[i] - media);
    }
    return sqrt(soma_quadrados / SensorCount);
}

void apresentar_estatisticas(int valoresLidos, const struct leitura leituras[], const struct InfoSensor sensores[], int SensorNo) {
    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");
    for (int i = 0; i < valoresLidos; i++) {
        printf("%s %d: %3.0f -> %6.2f\n",
               leituras[i].sensor, leituras[i].instante, leituras[i].valor_sensor, leituras[i].temperatura);
    }

    for (int s = 0; s < SensorNo; s++) {
        double *TempSensor = malloc((size_t)valoresLidos * sizeof(*TempSensor)); // Aloca memória para armazenar as temperaturas de cada sensor
        int *InstSensor = malloc((size_t)valoresLidos * sizeof(*InstSensor));// Aloca memória para armazenar os instantes correspondentes
        if (TempSensor == NULL || InstSensor == NULL) {
            fprintf(stderr, "Aviso: falta de memória ao calcular estatísticas\n");
            free(TempSensor);
            free(InstSensor);
            return;
        }
        int SensorCount = 0;

        for (int i = 0; i < valoresLidos; i++) {
            if (strcmp(leituras[i].sensor, sensores[s].nome) == 0) {
                TempSensor[SensorCount] = leituras[i].temperatura;
                InstSensor[SensorCount] = leituras[i].instante;
                SensorCount++;
            }
        }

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
    free(TempSensor);
        free(InstSensor);
}

int linha_duplicada(const char SensorLido[], int InstanteLido, const struct leitura leituras[], int valoresLidos) {
    for (int i = 0; i < valoresLidos; i++) {
        if (strcmp(leituras[i].sensor, SensorLido) == 0 && leituras[i].instante == InstanteLido) {
            return 1;
        }
    }
    return 0;
}

int capacidade(int capacidadesensor) {
    if (capacidadesensor == 0) {
        return 4;
    }
    return capacidadesensor * 2;
}
