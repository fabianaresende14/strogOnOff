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
int encontrar_sensor(const char sensor_lido[], const struct InfoSensor sensores[], int SensorNo);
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
int capacidade(int capacity);
int processar_ficheiro_leituras(FILE *fp2, const struct InfoSensor sensores[], int QuantSensores, struct leitura **leituras, int *capacidadeleituras, int *valoresLidos);

int main(int argc, char *argv[]) {
    int QuantSensores = 0;
    int capacidadesensores = 0;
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
            continue;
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

    int ficheiros_abertos = 0;
    int sem_memoria = 0;

    if (argc >= 2) { // Percorre todos os ficheiros passados na linha de comando
        for (int a = 1; a < argc; a++) {
            FILE *fp2 = fopen(argv[a], "r");
            if (fp2 == NULL) {
                fprintf(stderr, "Aviso: não foi possível abrir o ficheiro %s\n", argv[a]);
                continue;
            }
            ficheiros_abertos++;

            if (fgets(linha, sizeof(linha), fp2) == NULL) {
                fprintf(stderr, "Aviso: ficheiro de dados sem dados: %s\n", argv[a]);
                fclose(fp2);
                continue;
            }

            linha[strcspn(linha, "\r\n")] = '\0';
            if (strcmp(linha, "sensor,instante,valor") != 0) {
                fprintf(stderr, "Aviso: cabeçalho inválido em %s\n", argv[a]);
                fclose(fp2);
                continue;
            }

            if (processar_ficheiro_leituras(fp2, sensores, QuantSensores, &leituras, &capacidadeleituras, &valoresLidos) == -1) {
                sem_memoria = 1;
                fclose(fp2);
                break;
            }

            fclose(fp2);
        }
    }

    // 2. Se não houve argumentos ou nenhum ficheiro abriu, pede ao utilizador
    if (!sem_memoria && (argc < 2 || ficheiros_abertos == 0)) {
        FILE *fp2 = NULL;
        char nome_ficheiro[260];

        while (fp2 == NULL) {
            printf("Nome do ficheiro de dados: "); // Faz a leitura do nome do ficheiro de dados como anteriormente
            if (fgets(nome_ficheiro, sizeof(nome_ficheiro), stdin) == NULL) {
                free(leituras);
                free(sensores);
                return 1;
            }
            nome_ficheiro[strcspn(nome_ficheiro, "\r\n")] = '\0';
            if (nome_ficheiro[0] == '\0') {
                continue;
            }
            fp2 = fopen(nome_ficheiro, "r");
            if (fp2 == NULL) {
                printf("Ficheiro não encontrado\n");
            }
        }

        if (fgets(linha, sizeof(linha), fp2) == NULL) {
            fprintf(stderr, "Erro: ficheiro de dados sem dados\n");
            fclose(fp2);
            free(leituras);
            free(sensores);
            return 1;
        }

        linha[strcspn(linha, "\r\n")] = '\0'; // Remove o '\n' ou '\r\n' do final da linha lida
        if (strcmp(linha, "sensor,instante,valor") != 0) {
            fprintf(stderr, "Erro: cabeçalho inválido no ficheiro de dados\n");
            fclose(fp2);
            free(leituras);
            free(sensores);
            return 1;
        }

        if (processar_ficheiro_leituras(fp2, sensores, QuantSensores, &leituras, &capacidadeleituras, &valoresLidos) == -1) {
            sem_memoria = 1;
        }
        fclose(fp2);
    }

    if (valoresLidos > 0) {
        apresentar_estatisticas(valoresLidos, leituras, sensores, QuantSensores);
    }

    free(leituras);
    free(sensores);
    return sem_memoria ? 1 : 0;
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

    size_t nAlloc = (valoresLidos > 0) ? (size_t)valoresLidos : 1;

    for (int s = 0; s < SensorNo; s++) {
        double *TempSensor = malloc(nAlloc * sizeof(*TempSensor));
        int *InstSensor = malloc(nAlloc * sizeof(*InstSensor));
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

        free(TempSensor);
        free(InstSensor);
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

int capacidade(int capacity) {
    if (capacity == 0) {
        return 4; // Valor inicial para a capacidade
    }
    return capacity * 2;
}

int processar_ficheiro_leituras(FILE *fp2, const struct InfoSensor sensores[], int QuantSensores, struct leitura **leituras, int *capacidadeleituras, int *valoresLidos) {
    char linha[100];

    while (1) {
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

        char *virgula1 = strchr(linha, ',');
        char *virgula2 = (virgula1 != NULL) ? strchr(virgula1 + 1, ',') : NULL;
        if (virgula1 == NULL || virgula2 == NULL || strchr(virgula2 + 1, ',') != NULL) {
            printf("Linha inválida\n");
            continue;
        }

        int campos = sscanf(linha, " %19[^,],%d,%lf %c", sensor_lido, &instante_lido, &SensorValue, &extra);

        if (campos < 1) {
            printf("Linha inválida\n");
            continue;
        }

        size_t len_s = strlen(sensor_lido);
        while (len_s > 0 && (sensor_lido[len_s - 1] == ' ' || sensor_lido[len_s - 1] == '\t')) {
            sensor_lido[--len_s] = '\0';
        }

        int indice_sensor = encontrar_sensor(sensor_lido, sensores, QuantSensores);
        if (indice_sensor == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        if (campos != 3) {
            printf("Linha inválida\n");
            continue;
        }

        if (validacao_sensor(SensorValue)) {
            printf("Linha inválida\n");
            continue;
        }

        if (linha_duplicada(sensor_lido, instante_lido, *leituras, *valoresLidos)) {
            printf("Linha duplicada\n");
            continue;
        }

        double temperatura = calcular_temperatura(SensorValue, sensores[indice_sensor]);

        if (temperatura_valida(temperatura, sensores[indice_sensor])) {
            if (*valoresLidos >= *capacidadeleituras) {
                int nleituras = capacidade(*capacidadeleituras);
                struct leitura *temp = realloc(*leituras, (size_t)nleituras * sizeof(**leituras));
                if (temp == NULL) {
                    fprintf(stderr, "Aviso: falta de memória ao guardar leituras\n");
                    return -1;
                }
                *leituras = temp;
                *capacidadeleituras = nleituras;
            }

            printf("[%s]: %.2f (t=%d)\n", sensor_lido, temperatura, instante_lido);

            strcpy((*leituras)[*valoresLidos].sensor, sensor_lido);
            (*leituras)[*valoresLidos].instante = instante_lido;
            (*leituras)[*valoresLidos].valor_sensor = SensorValue;
            (*leituras)[*valoresLidos].temperatura = temperatura;
            (*valoresLidos)++;
        } else {
            printf("Valor fora da gama\n");
        }
    }

    return 0;
}
