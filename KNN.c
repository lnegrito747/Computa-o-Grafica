#include <stdio.h>
#include <math.h>

// Imagem original 4x4 (valores de 0 a 255 para R, G, B)
int imagem_original[4][4][3] = {
    {{255,0,0}, {0,255,0}, {0,0,255}, {255,255,0}},     // Vermelho, Verde, Azul, Amarelo
    {{0,255,255}, {255,0,255}, {255,255,255}, {0,0,0}}, // Ciano, Magenta, Branco, Preto
    {{128,0,0}, {0,128,0}, {0,0,128}, {128,128,0}},     // Cores escuras
    {{0,128,128}, {128,0,128}, {128,128,128}, {50,50,50}}
};

// Função para salvar a imagem no formato PPM
void salvar_ppm(const char* nome, int largura, int altura, int imagem[][largura][3]) {
    FILE* f = fopen(nome, "w");
    if (f == NULL) {
        printf("Erro ao criar o arquivo %s\n", nome);
        return;
    }
    fprintf(f, "P3\n%d %d\n255\n", largura, altura);
    for (int y = 0; y < altura; y++) {
        for (int x = 0; x < largura; x++) {
            fprintf(f, "%d %d %d ", imagem[y][x][0], imagem[y][x][1], imagem[y][x][2]);
        }
        fprintf(f, "\n");
    }
    fclose(f);
    printf("Imagem %s gerada com sucesso!\n", nome);
}

int main() {
    salvar_ppm("original_4x4.ppm", 4, 4, imagem_original);

    const int ORIG = 4;        // lado da imagem original
    const int resolucao = 16;  // lado da imagem nova
    const int K = 4;           // número de vizinhos
    int imagem_knn[16][16][3];

    for (int y = 0; y < resolucao; y++) {
        for (int x = 0; x < resolucao; x++) {
            // CORREÇÃO 1: mapeamento pelo CENTRO dos pixels.
            // Antes: fx = x / 16 * 3  -> ia só até 2,81 (imagem "puxada" para cima/esquerda).
            // Agora: o centro do pixel novo cai no lugar certo da grade original.
            float fx = (x + 0.5f) * ORIG / resolucao - 0.5f;
            float fy = (y + 0.5f) * ORIG / resolucao - 0.5f;

            float distancias[16];
            int indices[16];
            for (int i = 0; i < 16; i++) {
                int ox = i % ORIG;
                int oy = i / ORIG;
                distancias[i] = sqrtf((fx - ox) * (fx - ox) + (fy - oy) * (fy - oy));
                indices[i] = i;
            }

            // Ordena os vizinhos por distância (bubble sort simples)
            for (int i = 0; i < 16 - 1; i++) {
                for (int j = 0; j < 16 - i - 1; j++) {
                    if (distancias[j] > distancias[j+1]) {
                        float temp_d = distancias[j];
                        distancias[j] = distancias[j+1];
                        distancias[j+1] = temp_d;
                        int temp_i = indices[j];
                        indices[j] = indices[j+1];
                        indices[j+1] = temp_i;
                    }
                }
            }

            // CORREÇÃO 2: média PONDERADA pelo inverso da distância (IDW).
            // Vizinho mais perto pesa mais; isso evita o "acinzentado" da média simples.
            float r = 0.0f, g = 0.0f, b = 0.0f, soma_pesos = 0.0f;
            for (int k = 0; k < K; k++) {
                int idx = indices[k];
                int ox = idx % ORIG;
                int oy = idx / ORIG;
                float peso = 1.0f / (distancias[k] + 1e-6f);
                r += peso * imagem_original[oy][ox][0];
                g += peso * imagem_original[oy][ox][1];
                b += peso * imagem_original[oy][ox][2];
                soma_pesos += peso;
            }
            imagem_knn[y][x][0] = (int)(r / soma_pesos + 0.5f);
            imagem_knn[y][x][1] = (int)(g / soma_pesos + 0.5f);
            imagem_knn[y][x][2] = (int)(b / soma_pesos + 0.5f);
        }
    }

    salvar_ppm("knn_16x16_corrigido.ppm", 16, 16, imagem_knn);
    return 0;
}
