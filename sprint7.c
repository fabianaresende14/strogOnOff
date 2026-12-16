#include <stdio.h>
#include <string.h>
#include <math.h>

#define MaxLeituras 20
#define MinSensor 0
#define MaxSensor 1023
#define QuantSensores 3 // número de sensores existentes

// Estrutura para guardar a calibração e gama de cada sensor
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
    float valor_sensor;
    double temperatura;
};

// Protótipos das funções
int encontrar_sensor(char sensorLido[], struct InfoSensor sensores[], int SensorNo);
double calcular_temperatura(float SensorValue, struct InfoSensor sensores);
int temperatura_valida(double temperatura, struct InfoSensor sensor);
int validacao_sensor(float SensorValue);
double calcular_minimo(int SensorCount, double TempSensor[SensorCount]);
double calcular_maximo(int SensorCount, double TempSensor[SensorCount]);
double calcular_media(int SensorCount, double TempSensor[SensorCount]);
double calcular_desviopadrao(int SensorCount, double TempSensor[SensorCount], double media);
void apresentar_estatisticas(int valoresLidos, struct leitura leituras[], struct InfoSensor sensores[], int SensorNo);
int linha_duplicada(const char SensorLido[], int InstanteLido, const struct leitura leituras[], int valoresLidos);
int calcular_Indminimo(int SensorCount, double TempSensor[SensorCount]);
int calcular_Indmaximo(int SensorCount, double TempSensor[SensorCount]);

int main(void) {
    // Dados de calibração e gama dos sensores
    struct InfoSensor sensores[QuantSensores] = {
        {"TEMP1", 260.0, -20.0, -10.0, 190.0},
        {"TEMP2", 250.0, -15.0,   0.0, 150.0},
        {"TEMP3", 240.0, -10.0, -10.0, 100.0}
    };

    struct leitura leituras[MaxLeituras];
    int valoresLidos = 0;
    int leiturasProcessadas = 0;
    char linha[100];

    while (leiturasProcessadas < MaxLeituras) { // Não processar mais do que o máximo permitido
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            break;
        }

        linha[strcspn(linha, "\r\n")] = '\0';

        // Condição de saída
        if (strcmp(linha, "FIM") == 0) {
            break;
        }

        char sensor_lido[20];
        int instante_lido;
        float SensorValue;
        char extra;

        int campos = sscanf(linha, "%19s %d %f %c", sensor_lido, &instante_lido, &SensorValue, &extra);

        if (campos < 1) {
            continue; // Ignora linhas em branco
        }

        if (campos < 3) {
            printf("Linha inválida\n");
            continue;
        }

        int indice_sensor = encontrar_sensor(sensor_lido, sensores, QuantSensores);
        if (indice_sensor == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        if (campos != 3 || validacao_sensor(SensorValue)) {
            printf("Linha inválida\n");
            continue;
        }

        if (linha_duplicada(sensor_lido, instante_lido, leituras, valoresLidos)) {
            printf("Linha duplicada\n");
            continue;
        }

        double temperatura = calcular_temperatura(SensorValue, sensores[indice_sensor]);

        if (temperatura_valida(temperatura, sensores[indice_sensor])) {
            printf("%.2f\n", temperatura);

            strcpy(leituras[valoresLidos].sensor, sensor_lido);
            leituras[valoresLidos].instante = instante_lido;
            leituras[valoresLidos].valor_sensor = SensorValue;
            leituras[valoresLidos].temperatura = temperatura;
            valoresLidos++;
            leiturasProcessadas++;
        } else {
            printf("Valor fora da gama\n");
            leiturasProcessadas++;
        }
    }

    apresentar_estatisticas(valoresLidos, leituras, sensores, QuantSensores);

    return 0;
}

int encontrar_sensor(char sensor_lido[], struct InfoSensor sensores[], int SensorNo) {
    for (int i = 0; i < SensorNo; i++) {
        if (strcmp(sensor_lido, sensores[i].nome) == 0) {
            return i;
        }
    }
    return -1;
}

double calcular_temperatura(float SensorValue, struct InfoSensor sensores) {
    return ((sensores.ganho * SensorValue) / 1023.0) + sensores.desvio;
}

int temperatura_valida(double temperatura, struct InfoSensor sensor) {
    return temperatura >= sensor.temp_min && temperatura <= sensor.temp_max;
}

int validacao_sensor(float SensorValue) {
    return ((SensorValue != (int)SensorValue) || (SensorValue < MinSensor || SensorValue > MaxSensor));
}

double calcular_minimo(int SensorCount, double TempSensor[SensorCount]) {
    double minimo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
        }
    }
    return minimo;
}

double calcular_maximo(int SensorCount, double TempSensor[SensorCount]) {
    double maximo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
        }
    }
    return maximo;
}

int calcular_Indminimo(int SensorCount, double TempSensor[SensorCount]) {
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

int calcular_Indmaximo(int SensorCount, double TempSensor[SensorCount]) {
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

        if (SensorCount > 0) {
            double minimo = calcular_minimo(SensorCount, TempSensor);
            double maximo = calcular_maximo(SensorCount, TempSensor);
            double media = calcular_media(SensorCount, TempSensor);
            double desvio_padrao = calcular_desviopadrao(SensorCount, TempSensor, media);
            int InstMax = calcular_Indmaximo(SensorCount, TempSensor);
            int InstMin = calcular_Indminimo(SensorCount, TempSensor);

            printf("\nSensor %s\n", sensores[s].nome);
            printf("Número de valores lidos: %d\n", SensorCount);
            printf("Temperatura mínima:    %6.2f | Instante: %d\n", minimo, InstSensor[InstMin]);
            printf("Temperatura máxima:    %6.2f | Instante: %d\n", maximo, InstSensor[InstMax]);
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
