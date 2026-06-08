#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>

// Ekran Boyutları
#define WIDTH 1200
#define HEIGHT 600
#define RAYS_NUMBER 500

// Renk Tanımlamaları (HEX formatında)
#define COLOR_WHITE 0xFFFFFFFF
#define COLOR_BLACK 0x00000000
#define COLOR_RAY   0xFFD700FF // Altın sarısı ışın rengi

// Daire (Nesne) Yapısı
struct Circle {
    double x;
    double y;
    double radius;
};

// Işın Yapısı
struct Ray {
    double x_start;
    double y_start;
    double angle;
};

// Fonksiyon Prototipleri
void fill_circle(SDL_Surface* surface, struct Circle circle, Uint32 color);
void generate_rays(struct Circle circle, struct Ray rays[]);
void fill_rays(SDL_Surface* surface, struct Ray rays[], struct Circle obstacle, Uint32 color);

int main(int argc, char *argv[]) {
    // SDL Başlatma
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL baslatilamadi! Hata: %s\n", SDL_GetError());
        return 1;
    }

    // Pencere Oluşturma
    SDL_Window* window = SDL_CreateWindow("Ray Tracing Simulation", 
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                          WIDTH, HEIGHT, 0);
    if (!window) {
        printf("Pencere olusturulamadi! Hata: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Surface* surface = SDL_GetWindowSurface(window);

    // Nesnelerin İlk Konumları
    struct Circle light_source = {200, 300, 10};       // Işık kaynağı (Fare ile hareket edecek)
    struct Circle shadow_circle = {650, 300, 140};     // Engel nesnesi (Otomatik hareket edecek)
    
    struct Ray rays[RAYS_NUMBER];
    
    double obstacle_speed_y = 4.0; // Engel hareket hızı
    bool simulation_running = true;
    SDL_Event event;

    // Ana Döngü
    while (simulation_running) {
        // Etkinlik (Event) Yönetimi
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                simulation_running = false;
            }
            // Fare hareket ettiğinde ve sol tık basılıyken ışık kaynağını taşı
            if (event.type == SDL_MOUSEMOTION && (event.motion.state & SDL_BUTTON_LMASK)) {
                light_source.x = event.motion.x;
                light_source.y = event.motion.y;
            }
        }

        // Engel Nesnesinin Otomatik Hareketi (Yukarı-Aşağı Sekme)
        shadow_circle.y += obstacle_speed_y;
        if (shadow_circle.y - shadow_circle.radius < 0 || shadow_circle.y + shadow_circle.radius > HEIGHT) {
            obstacle_speed_y = -obstacle_speed_y; // Sınıra çarpınca yönü tersine çevir
        }

        // Arka Planı Temizle (Ekranı Siyaha Boya)
        SDL_Rect erase_rect = {0, 0, WIDTH, HEIGHT};
        SDL_FillRect(surface, &erase_rect, COLOR_BLACK);

        // Işınları Hesapla ve Çiz
        generate_rays(light_source, rays);
        fill_rays(surface, rays, shadow_circle, COLOR_RAY);

        // Nesneleri Ekrana Çiz (Işınların Üstünde Kalmaları İçin Sonra Çiziliyor)
        fill_circle(surface, light_source, COLOR_WHITE);
        fill_circle(surface, shadow_circle, COLOR_WHITE);

        // Ekranı Güncelle ve FPS Sınırla
        SDL_UpdateWindowSurface(window);
        SDL_Delay(16); // Yaklaşık 60 FPS
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

// Ekrana İçi Dolu Daire Çizen Fonksiyon
void fill_circle(SDL_Surface* surface, struct Circle circle, Uint32 color) {
    double radius_squared = circle.radius * circle.radius;
    
    // Sadece daireyi kapsayan kare alanda pikselleri tara (Performans için)
    for (double x = circle.x - circle.radius; x <= circle.x + circle.radius; x++) {
        for (double y = circle.y - circle.radius; y <= circle.y + circle.radius; y++) {
            double distance_squared = pow(x - circle.x, 2) + pow(y - circle.y, 2);
            
            if (distance_squared <= radius_squared) {
                SDL_Rect pixel = {(int)x, (int)y, 1, 1};
                SDL_FillRect(surface, &pixel, color);
            }
        }
    }
}

// Işık Kaynağından Çevreye Yayılacak Açıları Belirleyen Fonksiyon
void generate_rays(struct Circle circle, struct Ray rays[]) {
    for (int i = 0; i < RAYS_NUMBER; i++) {
        struct Ray ray;
        ray.x_start = circle.x;
        ray.y_start = circle.y;
        // 0 ile 2*PI (360 derece) arasında eşit açılar dağıt
        ray.angle = ((double)i / RAYS_NUMBER) * 2 * M_PI; 
        rays[i] = ray;
    }
}

// Işınları İlerleten ve Çarpışma Testi Yapan Fonksiyon (Core Ray Tracing)
void fill_rays(SDL_Surface* surface, struct Ray rays[], struct Circle obstacle, Uint32 color) {
    double obstacle_radius_squared = obstacle.radius * obstacle.radius;

    for (int i = 0; i < RAYS_NUMBER; i++) {
        struct Ray ray = rays[i];
        
        double x_draw = ray.x_start;
        double y_draw = ray.y_start;
        
        bool end_of_screen = false;
        bool object_hit = false;

        // Işın ekrandan çıkana veya nesneye çarpana kadar adım adım ilerle
        while (!end_of_screen && !object_hit) {
            // Trigonometri ile ışını açısına göre 1 piksel ileri taşı
            x_draw += cos(ray.angle);
            y_draw += sin(ray.angle);

            // Ekran sınır kontrolü
            if (x_draw < 0 || x_draw > WIDTH || y_draw < 0 || y_draw > HEIGHT) {
                end_of_screen = true;
            }

            // Engel nesnesine çarptı mı? (Mesafe Kontrolü)
            double distance_squared = pow(x_draw - obstacle.x, 2) + pow(y_draw - obstacle.y, 2);
            if (distance_squared <= obstacle_radius_squared) {
                object_hit = true; // Çarptıysa döngü kırılır ve ışın orada sonlanır (Arka taraf gölge kalır)
            }

            // Işın pikselini ekrana çiz
            if (!object_hit) {
                SDL_Rect ray_point = {(int)x_draw, (int)y_draw, 1, 1};
                SDL_FillRect(surface, &ray_point, color);
            }
        }
    }
}