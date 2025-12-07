#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/dma.h"

#define UART_ID uart0
#define BAUD_RATE 115200
#define UART_TX_PIN 0
#define UART_RX_PIN 1

/** Leds Para Depuração */
#define LED_CPU 12      // LED que indica atividade da CPU (led Azul)
#define LED_DMA 13      // Led que indica atividade do DMA (led vermelho)

// Variáveis globais 
static int dma_channel;
static volatile bool dma_done = false;


int main() {
    stdio_init_all();
    
    // Aguarda conexão USB
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }
    
    gpio_init(LED_CPU);
    gpio_init(LED_DMA);
    gpio_set_dir(LED_CPU, GPIO_OUT);
    gpio_set_dir(LED_DMA, GPIO_OUT);
    

    uart_init(UART_ID, BAUD_RATE);
    gpio_set_function(UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART_RX_PIN, GPIO_FUNC_UART);
    
    printf("Sistema pronto! Enviando dados via DMA...\n");
    
    // Prepara mensagem
    char message[] = "DMA FUNCIONANDO!\n";
    int msg_len = sizeof(message) - 1;  // Retira o \0 da string
    
    // Pega canal DMA
    dma_channel = dma_claim_unused_channel(true);
    
    while (true) {
        static int counter = 0;
        
        // Atualiza mensagem
        message[0] = 'A' + (counter % 26);  // Muda primeiro caractere
        
        // LED DMA ligado (início transferência)
        gpio_put(LED_DMA, 1);
        dma_done = false;
        
        // Configura DMA
        // Obtém a configuração padrão para o canal DMA especificado
        dma_channel_config config = dma_channel_get_default_config(dma_channel);
        // Define o tamanho de cada transferência individual (8 bits = 1 byte)
        channel_config_set_transfer_data_size(&config, DMA_SIZE_8); 
        // Configura o incremento do endereço de leitura (origem)
        channel_config_set_read_increment(&config, true);
        // Configura o incremento do endereço de escrita (destino) - nesse caso, desativa o incremento
        channel_config_set_write_increment(&config, false);
        // Define o "gatilho" de transferência
        channel_config_set_dreq(&config, DREQ_UART0_TX);
        
        // Inicia transferência
        dma_channel_configure(dma_channel, &config,
            &uart_get_hw(UART_ID)->dr,  // Escreve na UART
            message,                    // Lê da memória
            msg_len,                    // Tamanho
            true                        // Inicia agora
        );
        
        printf("Enviando via DMA: %s", message);
        
        // ENQUANTO DMA TRABALHA, CPU FAZ OUTRAS COISAS
        int cpu_work = 0;
        while (dma_channel_is_busy(dma_channel)) {
            // Pisca LED da CPU (mostra que está ativa)
            gpio_put(LED_CPU, !gpio_get(LED_CPU));
            
            // Simula trabalho da CPU
            for (volatile int i = 0; i < 10000; i++) {
                // Operações de CPU
            }
            
            cpu_work++;
        }
        
        // LED DMA desligado (transferência completa)
        gpio_put(LED_DMA, 0);
        
        printf("DMA terminou! CPU fez %d tarefas durante a transferência\n", cpu_work);
        
        counter++;
        sleep_ms(2000);  // Aguarda 2 segundos
    }
    
    return 0;
}