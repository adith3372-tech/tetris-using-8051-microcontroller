#include <reg52.h>

sbit DIN  = P1^0;
sbit LOAD = P1^1;
sbit CLK  = P1^2;

sbit BTN_LEFT   = P3^2;
sbit BTN_RIGHT  = P3^3;
sbit BTN_ROTATE = P3^4;
sbit BTN_DROP   = P3^5;

// Function prototypes
void send_byte(unsigned char dat);
void write_max_dual(unsigned char reg, unsigned char data1, unsigned char data2);
void init_display(void);
bit check_collision(signed char x, signed char y, unsigned char shape, unsigned char rot);
void lock_block(void);
void clear_lines(void);
void spawn_block(void);
void render(void);
void delay(unsigned int ms);
unsigned char random(void);

unsigned char board[16];

unsigned char code SHAPES[7][4][4] = {
    // I-Shape
    {
        {0x0F, 0x00, 0x00, 0x00},
        {0x02, 0x02, 0x02, 0x02},
        {0x0F, 0x00, 0x00, 0x00},
        {0x02, 0x02, 0x02, 0x02}
    },
    // O-Shape
    {
        {0x03, 0x03, 0x00, 0x00},
        {0x03, 0x03, 0x00, 0x00},
        {0x03, 0x03, 0x00, 0x00},
        {0x03, 0x03, 0x00, 0x00}
    },
    // T-Shape
    {
        {0x07, 0x02, 0x00, 0x00},
        {0x02, 0x03, 0x02, 0x00},
        {0x02, 0x07, 0x00, 0x00},
        {0x02, 0x06, 0x02, 0x00}
    },
    // S-Shape
    {
        {0x06, 0x03, 0x00, 0x00},
        {0x02, 0x03, 0x01, 0x00},
        {0x06, 0x03, 0x00, 0x00},
        {0x02, 0x03, 0x01, 0x00}
    },
    // Z-Shape
    {
        {0x03, 0x06, 0x00, 0x00},
        {0x02, 0x03, 0x02, 0x00},
        {0x03, 0x06, 0x00, 0x00},
        {0x04, 0x06, 0x02, 0x00}
    },
    // L-Shape
    {
        {0x07, 0x01, 0x00, 0x00},
        {0x03, 0x02, 0x02, 0x00},
        {0x04, 0x07, 0x00, 0x00},
        {0x02, 0x02, 0x03, 0x00}
    },
    // J-Shape
    {
        {0x07, 0x04, 0x00, 0x00},
        {0x02, 0x02, 0x03, 0x00},
        {0x01, 0x07, 0x00, 0x00},
        {0x03, 0x02, 0x02, 0x00}
    }
};

unsigned char code SHAPE_WIDTH[7][4] = {
    {4, 1, 4, 1}, {2, 2, 2, 2}, {3, 2, 3, 2},
    {3, 2, 3, 2}, {3, 2, 3, 2}, {3, 2, 3, 2}, {3, 2, 3, 2}
};

unsigned char code SHAPE_HEIGHT[7][4] = {
    {1, 4, 1, 4}, {2, 2, 2, 2}, {2, 3, 2, 3},
    {2, 3, 2, 3}, {2, 3, 2, 3}, {2, 3, 2, 3}, {2, 3, 2, 3}
};

signed char p_x = 3, p_y = 0;
unsigned char rotation = 0;
unsigned char current_shape = 0;
unsigned int gravity_counter = 0;
bit block_locked = 0;
unsigned int rand_seed = 12345;

void delay(unsigned int ms) {
    unsigned int i, j;
    for(i = 0; i < ms; i++) 
        for(j = 0; j < 120; j++);
}

unsigned char random(void) {
    rand_seed = (rand_seed * 1103515245UL + 12345UL) & 0x7FFFFFFF;
    return (unsigned char)((rand_seed >> 8) % 7);
}

void send_byte(unsigned char dat) {
    unsigned char i;
    for (i = 0; i < 8; i++) {
        CLK = 0; 
        DIN = (dat & 0x80) ? 1 : 0; 
        dat <<= 1; 
        CLK = 1;
    }
}

// Send to BOTH cascaded displays
// data2 = Display 2 (top/far), data1 = Display 1 (bottom/near)
void write_max_dual(unsigned char reg, unsigned char data1, unsigned char data2) {
    LOAD = 0;
    // Send to Display 2 first (furthest from MCU)
    send_byte(reg);
    send_byte(data2);
    // Then Display 1 (closest to MCU)
    send_byte(reg);
    send_byte(data1);
    LOAD = 1;
    CLK = 0; // Ensure CLK is low
}

void init_display(void) {
    unsigned char i;
    
    // Clear all rows on both displays
    for(i = 1; i <= 8; i++) {
        write_max_dual(i, 0x00, 0x00);
    }
    
    delay(10);
    
    // Initialize BOTH displays with same settings
    write_max_dual(0x09, 0x00, 0x00); // Decode mode: none
    delay(1);
    write_max_dual(0x0A, 0x03, 0x03); // Intensity: 3/15
    delay(1);
    write_max_dual(0x0B, 0x07, 0x07); // Scan limit: all 8 rows
    delay(1);
    write_max_dual(0x0C, 0x01, 0x01); // Shutdown: normal operation
    delay(1);
    write_max_dual(0x0F, 0x00, 0x00); // Display test: off
    delay(10);
}

bit check_collision(signed char x, signed char y, unsigned char shape, unsigned char rot) {
    unsigned char i;
    signed char check_y;
    unsigned char shifted_shape;
    unsigned char width = SHAPE_WIDTH[shape][rot];
    unsigned char height = SHAPE_HEIGHT[shape][rot];
    
    if(x < 0) return 1;
    if(x + width > 8) return 1;
    if(y < 0) return 1;
    if(y + height > 16) return 1;
    
    for(i = 0; i < 4; i++) {
        if(SHAPES[shape][rot][i] != 0) {
            check_y = y + i;
            if(check_y >= 0 && check_y < 16) {
                shifted_shape = SHAPES[shape][rot][i] << x;
                if((board[check_y] & shifted_shape) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void lock_block(void) {
    unsigned char i;
    signed char lock_y;
    
    for(i = 0; i < 4; i++) {
        if(SHAPES[current_shape][rotation][i] != 0) {
            lock_y = p_y + i;
            if(lock_y >= 0 && lock_y < 16) {
                board[lock_y] |= (SHAPES[current_shape][rotation][i] << p_x);
            }
        }
    }
}

void clear_lines(void) {
    signed char r;
    unsigned char above;
    
    for(r = 15; r >= 0; r--) {
        if(board[r] == 0xFF) {
            for(above = r; above > 0; above--) {
                board[above] = board[above - 1];
            }
            board[0] = 0;
            r++;
        }
    }
}

void spawn_block(void) {
    rand_seed += TL0 + (TH0 << 8);
    
    current_shape = random();
    p_x = 3;
    p_y = 0;
    rotation = 0;
    block_locked = 0;
    gravity_counter = 0;
    
    if(current_shape == 0) p_x = 2;
    else p_x = 3;
    
    if(check_collision(p_x, p_y, current_shape, rotation)) {
        unsigned char i;
        for(i = 0; i < 16; i++) board[i] = 0;
        delay(500);
    }
}

void render(void) {
    unsigned char r;
    unsigned char row_data1, row_data2;
    
    // Prepare all 16 rows
    for(r = 0; r < 8; r++) {
        // Bottom display (Display 1) - rows 0-7
        row_data1 = board[r];
        if(!block_locked && r >= p_y && r < p_y + 4) {
            row_data1 |= (SHAPES[current_shape][rotation][r - p_y] << p_x);
        }
        
        // Top display (Display 2) - rows 8-15
        row_data2 = board[r + 8];
        if(!block_locked && (r + 8) >= p_y && (r + 8) < p_y + 4) {
            row_data2 |= (SHAPES[current_shape][rotation][(r + 8) - p_y] << p_x);
        }
        
        // Send to both displays (row 1-8 corresponds to register 1-8)
        write_max_dual(r + 1, row_data1, row_data2);
    }
}

void main(void) {
    unsigned char i;
    
    // Initialize timer for randomness
    TMOD = 0x01;
    TH0 = 0;
    TL0 = 0;
    TR0 = 1;
    
    // Clear board
    for(i = 0; i < 16; i++) board[i] = 0;
    
    // Initialize displays
    init_display();
    delay(100);
    
    spawn_block();
    
    while(1) {
        if(!block_locked) {
            gravity_counter++;
            if(gravity_counter > 50) {
                if(!check_collision(p_x, p_y + 1, current_shape, rotation)) {
                    p_y++;
                } else {
                    lock_block();
                    block_locked = 1;
                    clear_lines();
                    delay(200);
                    spawn_block();
                }
                gravity_counter = 0;
            }
        }
        
        if(!block_locked) {
            if(BTN_LEFT == 0) {
                if(!check_collision(p_x - 1, p_y, current_shape, rotation)) {
                    p_x--;
                }
                while(BTN_LEFT == 0);
                delay(50);
            }
            
            if(BTN_RIGHT == 0) {
                if(!check_collision(p_x + 1, p_y, current_shape, rotation)) {
                    p_x++;
                }
                while(BTN_RIGHT == 0);
                delay(50);
            }
            
            if(BTN_ROTATE == 0) {
                unsigned char new_rot = (rotation + 1) % 4;
                if(!check_collision(p_x, p_y, current_shape, new_rot)) {
                    rotation = new_rot;
                } else if(p_x > 0 && !check_collision(p_x - 1, p_y, current_shape, new_rot)) {
                    p_x--;
                    rotation = new_rot;
                } else if(!check_collision(p_x + 1, p_y, current_shape, new_rot)) {
                    p_x++;
                    rotation = new_rot;
                }
                while(BTN_ROTATE == 0);
                delay(50);
            }
            
            if(BTN_DROP == 0) {
                if(!check_collision(p_x, p_y + 1, current_shape, rotation)) {
                    p_y++;
                    gravity_counter = 0;
                } else {
                    lock_block();
                    block_locked = 1;
                    clear_lines();
                    delay(100);
                    spawn_block();
                }
                delay(50);
            }
        }
        
        render();
        delay(10);
    }
}