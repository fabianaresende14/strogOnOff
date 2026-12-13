#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#define MinSensor 0
#define MaxSensor 1023
#define MinTemperatura -10
#define MaxTemperatura 190

// Estrutura para guardar a calibração dos sensores contndo o nome, ganho e desvio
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
int capacidade(int capacidadesensor); 

int main(int argc, char *argv[]) {
    int QuantSensores;
    int capacidadesensores = 0;
    //Dados de calibração dos sensores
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
        if(fgets(linha, sizeof(linha), fp) == NULL){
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

    if (contador >= capacidadesensores) {
        int nsensores = capacidade(capacidadesensores);
        struct InfoSensor *temp = realloc(sensores, (size_t)nsensores * sizeof(*sensores));
        if(temp == NULL){
            fprintf(stderr, "Erro, falha na alocação de memória\n");
            free(sensores);
            fclose(fp);
            return 1;
        }
        sensores = temp;
        capacidadesensores = nsensores;
    }

    if(sscanf(linha, " %19[^,],%lf,%lf,%lf,%lf", sensores[contador].nome, &sensores[contador].ganho, &sensores[contador].desvio, &sensores[contador].temp_min, &sensores[contador].temp_max) == 5) {
        // Remove eventuais espaços no fim do nome
        size_t len = strlen(sensores[contador].nome);
        while (len > 0 && (sensores[contador].nome[len - 1] == ' ' || sensores[contador].nome[len - 1] == '\t')) {
            sensores[contador].nome[--len] = '\0';
        }
        contador++;
    }
    else{
            fprintf(stderr, "Erro: linha mal formatada em sensores.csv: %s\n", linha);
            continue; // Ignora a linha mal formatada e continua a ler o ficheiro
    }
    }
    
    fclose(fp);
    QuantSensores = contador;

    FILE *fp2 = NULL;
    if (argc >= 2) { // Ter também o nome do ficheiro a abrir
        fp2 = fopen(argv[1], "r");
    }

    char nome_ficheiro[260];
    while (fp2 == NULL) {
        printf("Nome do ficheiro de dados: "); //Caso não seja fornecido o nome do ficheiro de dados, pede ao utilizador para o fornecer
        if (fgets(nome_ficheiro, sizeof(nome_ficheiro), stdin) == NULL) { // Se houver erro na leitura do nome do ficheiro, termina o programa
            free(sensores);
            return 1;
        }
        nome_ficheiro[strcspn(nome_ficheiro, "\r\n")] = '\0';
        if (nome_ficheiro[0] == '\0'){
            continue;
        }
        fp2 = fopen(nome_ficheiro, "r");
        if (fp2 == NULL) {
            printf("Ficheiro não encontrado\n");
        }
    }

    if (fgets(linha, sizeof(linha), fp2) == NULL) { // Verifica se o ficheiro de dados está vazio
        fprintf(stderr, "Erro: ficheiro de dados sem dados\n");
        fclose(fp2);
        free(sensores);
        return 1;
    }

    linha[strcspn(linha, "\r\n")] = '\0'; // Remove eventuais caracteres de nova linha

    if (strcmp(linha, "sensor,instante,valor") != 0){ // Verifica se o cabeçalho do ficheiro de dados é válido
        fprintf(stderr, "Erro: cabeçalho inválido no ficheiro de dados\n");
        fclose(fp2);
        free(sensores);
        return 1;
    }

    for (int i = 0; i < QuantSensores; i++) {
        printf("Sensor: %s, Ganho: %.2f, Desvio: %.2f, Temp Min: %.2f, Temp Max: %.2f\n",
               sensores[i].nome, sensores[i].ganho, sensores[i].desvio, sensores[i].temp_min, sensores[i].temp_max);
    }
       
        
        // Condição de saída
    while (1) { // Loop infinito até encontrar a condição de saída pois foi eliminado o contador de linhas do ficheiro de leituras
        if (fgets(linha, sizeof(linha), fp2) == NULL) { // a função fgets devolve NULL se der erro
            break;
        }

        // Condição de saída
        linha[strcspn(linha, "\r\n")] = '\0';

        if (linha[0] == '\0') {
            continue; // Ignora linhas em branco
        }

        // Condição de saída
        if (strcmp(linha, "FIM") == 0) {
            break;
        }
        
        char sensor_lido[20];
        int instante_lido;
        float SensorValue;
        char extra; // Para detetar caracteres inválidos após os números (ex: "TEMP2 2 10abc")

        int campos = sscanf(linha, "%19s %d %f %c", sensor_lido, &instante_lido, &SensorValue, &extra);

        if (campos < 1) {
            continue;
        }

        // 1. Validar formato da linha (3 campos sem lixo extra)
        if (campos != 3) {
            printf("Linha inválida\n");
            continue;
        }

        // 2. Verificar se o sensor existe
        int indice_sensor = encontrar_sensor(sensor_lido, sensores, QuantSensores);
        if (indice_sensor == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        // 3. Validar o valor bruto do sensor
        if (validacao_sensor(SensorValue)) {
            printf("Linha inválida\n");
            continue;
        }

        // Verificar se a linha desligada
        if (linha_duplicada(sensor_lido, instante_lido, leituras, valoresLidos)) {
            printf("Linha duplicada\n");
            continue;
        }

        // Calcular e validar a temperatura
        double temperatura = calcular_temperatura(SensorValue, sensores[indice_sensor]);

        if (temperatura_valida(temperatura,sensores[indice_sensor])) {
            printf("%.2f\n", temperatura);

            if (valoresLidos >= capacidadeleituras) { // memória dinâmica para o array de leituras
                int nleituras = capacidade(capacidadeleituras);
                struct leitura *temp = realloc(leituras, (size_t)nleituras * sizeof(*leituras));
                if (temp == NULL) {
                    fprintf(stderr, "Aviso: falta de memória ao guardar leituras\n");
                    break;
                }
                leituras = temp;
                capacidadeleituras = nleituras;
            }

            // Guardar na struct de leituras
            strcpy(leituras[valoresLidos].sensor, sensor_lido); // Tem strcpy para copiar o nome do sensor para a struct pois trata-se de uma string
            leituras[valoresLidos].instante = instante_lido;
            leituras[valoresLidos].valor_sensor = SensorValue;
            leituras[valoresLidos].temperatura = temperatura;
            valoresLidos++;
        } else {
            printf("Valor fora da gama\n");
        }
    }
    fclose(fp2);

    apresentar_estatisticas(valoresLidos, leituras, sensores, QuantSensores);
    
    free(sensores);
    free(leituras);
    return 0;
}

// Procura o nome do sensor na lista de configuraões e devolve o índice (ou -1 se não existir)
int encontrar_sensor(char sensor_lido[], struct InfoSensor sensores[], int SensorNo) {
    for (int i = 0; i < SensorNo; i++) {
        if (strcmp(sensor_lido, sensores[i].nome) == 0) {
            return i;
        }
    }
    return -1;
}

// Calcula a temperatura usando o ganho e desvio específicos do sensor e devolve o valor da temperatura
double calcular_temperatura(float SensorValue, struct InfoSensor sensores) {
    double res = ((sensores.ganho * SensorValue) / 1023.0) + sensores.desvio;
    return res;
}

// Condição para a temperatura estar dentro dos valores máximos e mínimos permitidos
int temperatura_valida(double temperatura, struct InfoSensor sensor) {
    return temperatura >= sensor.temp_min && temperatura <= sensor.temp_max;
}

// Condição para verificar se o valor do sensor é inválido 
int validacao_sensor(float SensorValue) {
    double val = (double)SensorValue;
    if (val < MinSensor || val > MaxSensor) {
        return 1;
    }
    return floor(val) != val;
}
// Cálcula o valor mínimo do array de temperaturas, retornando-o, assim como a sua ordem no array
double calcular_minimo(int SensorCount, double TempSensor[SensorCount]) {
    if (SensorCount <= 0) return 0.0;
    double minimo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] < minimo) {
            minimo = TempSensor[i];
        }
    }
    return minimo;
}

double calcular_maximo(int SensorCount, double TempSensor[SensorCount]) {
    if (SensorCount <= 0) return 0.0;
    double maximo = TempSensor[0];
    for (int i = 1; i < SensorCount; i++) {
        if (TempSensor[i] > maximo) {
            maximo = TempSensor[i];
        }
    }
    return maximo;
}

int calcular_Indminimo(int SensorCount, double TempSensor[SensorCount]) {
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

int calcular_Indmaximo(int SensorCount, double TempSensor[SensorCount]) {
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
// Cálcula a média do array de temperaturas através da soma dos elementos e retorna-a
double calcular_media(int SensorCount, double TempSensor[SensorCount]) {
    double soma = 0;
    for (int i = 0; i < SensorCount; i++) {
        soma += TempSensor[i];
    }
    return soma / SensorCount;
}
// Cálcula o desvio padrão do array de temperaturas através da fórmula do desvio padrão e retorna-o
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
        size_t nAlloc = (valoresLidos > 0) ? (size_t)valoresLidos : 1; //funciona como um if (valoresLidos > 0) então é igual a (size_t)valoresLidos, caso contrário 1)
        double *TempSensor = malloc(nAlloc * sizeof(double)); // Array para armazenar as temperaturas do sensor atual
        int *InstSensor = malloc(nAlloc * sizeof(int));
        int SensorCount = 0;
        if (TempSensor == NULL || InstSensor == NULL) {
            fprintf(stderr, "Aviso: falta de memória ao calcular estatísticas\n");
            free(TempSensor);
            free(InstSensor);
            break;
        }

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

int capacidade(int capacity){
    if(capacity == 0){
        return 4;
    }
        return capacity * 2;
}
