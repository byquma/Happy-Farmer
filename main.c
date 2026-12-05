#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#define INVENTORY_SIZE 10
#define ITEM_TYPES 10
#define ITEM_NAME_LEN 32
#define FARMER_NAME_LEN 33
#define LINE_LEN 256
#define HOURS_PER_DAY 24
#define START_HOUR 8
#define ITEM_FILE "items.txt"
#define INPUT_FILE "input.txt"
#define OUTPUT_FILE "output.txt"
#define DIARY_FILE "diary.txt"

// Лаба 2
static void show_inventory(const int inventory[INVENTORY_SIZE],
                           char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    puts("--- INVENTORY ---");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        if (id < 0 || id >= ITEM_TYPES) id = 0;
        printf("Slot %d: [%d] %s\n", i, id, names[id]);
    }
}

static int read_line(const char *prompt, char *out, size_t size) {
    if (size < 2) return 0;
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(out, (int)size, stdin)) return 0;
    size_t n = strlen(out);
    if (n > 0 && out[n - 1] == '\n') {
        out[n - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) { }
    }
    return 1;
}

static int read_int(const char *prompt, int min, int max, int *value) {
    char line[LINE_LEN];
    while (read_line(prompt, line, sizeof(line))) {
        char *end;
        errno = 0;
        long n = strtol(line, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (end != line && *end == '\0' && errno == 0 && n >= min && n <= max) {
            *value = (int)n;
            return 1;
        }
        printf("Enter a number from %d to %d.\n", min, max);
    }
    return 0;
}

static void ensure_sample_files(void) {
    FILE *f = fopen(ITEM_FILE, "r");
    if (f) {
        fclose(f);
    } else {
        f = fopen(ITEM_FILE, "w");
        if (f) {
            fputs("0 Empty\n1 Wood\n2 Stone\n3 Seeds\n4 Berries\n"
                  "5 Ore\n6 Cloth\n7 Tool\n8 Potion\n9 Gem\n", f);
            fclose(f);
        }
    }

    f = fopen(INPUT_FILE, "r");
    if (f) {
        fclose(f);
    } else {
        f = fopen(INPUT_FILE, "w");
        if (f) {
            fputs("Pumpkin grows for 12 days and needs watering.\n"
                  "Stone walls keep animals outside.\n"
                  "WATERING should be regular in summer.\n"
                  "A farmer can collect seeds near the farm.\n"
                  "Sunlight and watering help crops.\n", f);
            fclose(f);
        }
    }
}


static void load_items(char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    const char *defaults[ITEM_TYPES] = {
        "Empty", "Wood", "Stone", "Seeds", "Berries",
        "Ore", "Cloth", "Tool", "Potion", "Gem"
    };
    for (int i = 0; i < ITEM_TYPES; i++) {
        snprintf(names[i], ITEM_NAME_LEN, "%s", defaults[i]);
    }
    FILE *f = fopen(ITEM_FILE, "r");
    if (!f) {
        puts("items.txt is missing. Using default item names.");
        return;
    }
    char line[LINE_LEN], name[ITEM_NAME_LEN];
    int id;
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "%d %31s", &id, name) == 2 &&
            id >= 0 && id < ITEM_TYPES) {
            snprintf(names[id], ITEM_NAME_LEN, "%s", name);
        }
    }
    fclose(f);
}

static void show_time(int day, int hour) {
    printf("Current time: Day %d, %02d:00\n", day, hour);
}

static void work_hours(int *day, int *hour) {
    int amount;
    if (!read_int("How many hours to work? ", 1, 1000, &amount)) return;
    int total = *hour + amount;
    *day += total / HOURS_PER_DAY;
    *hour = total % HOURS_PER_DAY;
    show_time(*day, *hour);
}

static void reverse_inventory(int inventory[INVENTORY_SIZE],
                              char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    puts("Before reversing:");
    show_inventory(inventory, names);
    for (int i = 0; i < INVENTORY_SIZE / 2; i++) {
        int j = INVENTORY_SIZE - 1 - i;
        int temp = inventory[i];
        inventory[i] = inventory[j];
        inventory[j] = temp;
    }
    puts("After reversing:");
    show_inventory(inventory, names);
}

static void find_item(int inventory[INVENTORY_SIZE],
                      char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    char name[ITEM_NAME_LEN];
    if (!read_line("Item name: ", name, sizeof(name))) return;
    int wanted = -1;
    for (int i = 0; i < ITEM_TYPES; i++) {
        if (strcmp(names[i], name) == 0) {
            wanted = i;
            break;
        }
    }
    if (wanted < 0) {
        puts("This item name is not in the catalog.");
        return;
    }
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inventory[i] == wanted) {
            printf("Found in slot %d\n", i);
            found = 1;
        }
    }
    if (!found) puts("No matching item in your backpack.");
}

static void print_diary(FILE *f, const char *name, int day, int hour,
                        int inventory[INVENTORY_SIZE],
                        char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    fprintf(f, "Farmer: %s\nDay %d, %02d:00\n", name, day, hour);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, "Slot %d: %s\n", i, names[inventory[i]]);
    }
    fputc('\n', f);
}

static void write_diary(const char *name, int day, int hour,
                        int inventory[INVENTORY_SIZE],
                        char names[ITEM_TYPES][ITEM_NAME_LEN]) {
    FILE *f = fopen(DIARY_FILE, "a");
    if (!f) {
        puts("Could not open diary.txt");
        return;
    }
    print_diary(stdout, name, day, hour, inventory, names);
    print_diary(f, name, day, hour, inventory, names);
    fclose(f);
    puts("Diary updated.");
}

/* Lab 3, variant 3: a basic case-insensitive article search. */
static int letters_match(char a, char b) {
    return tolower((unsigned char)a) == tolower((unsigned char)b);
}
// Лаба 3
static void search_encyclopedia(void) {
    char word[ITEM_NAME_LEN];
    if (!read_line("Search word: ", word, sizeof(word))) return;
    if (!word[0]) {
        puts("Enter a nonempty search word.");
        return;
    }
    FILE *in = fopen(INPUT_FILE, "r");
    if (!in) {
        puts("input.txt was not found.");
        return;
    }
    FILE *out = fopen(OUTPUT_FILE, "w");
    if (!out) {
        fclose(in);
        puts("Cannot create output.txt");
        return;
    }
    char line[LINE_LEN];
    size_t word_len = strlen(word);
    int line_no = 0, found = 0;
    while (fgets(line, sizeof(line), in)) {
        line_no++;
        size_t length = strlen(line);
        int matches = 0;
        for (size_t i = 0; i + word_len <= length; i++) {
            size_t j = 0;
            while (j < word_len && letters_match(line[i + j], word[j])) j++;
            if (j == word_len) {
                matches = 1;
                break;
            }
        }
        if (!matches) continue;
        found++;
        FILE *files[2] = {stdout, out};
        for (int k = 0; k < 2; k++) {
            FILE *dest = files[k];
            fprintf(dest, "%d: ", line_no);
            for (size_t i = 0; i < length;) {
                size_t j = 0;
                while (j < word_len && i + j < length &&
                       letters_match(line[i + j], word[j])) j++;
                if (j == word_len) {
                    fprintf(dest, "[");
                    fwrite(line + i, 1, word_len, dest);
                    fprintf(dest, "]");
                    i += word_len;
                } else {
                    fputc(line[i++], dest);
                }
            }
            if (!length || line[length - 1] != '\n') fputc('\n', dest);
        }
    }
    if (!found) {
        puts("Nothing found.");
        fputs("Nothing found.\n", out);
    }
    fclose(in);
    fclose(out);
    printf("Articles found: %d\n", found);
}

static void print_menu(const char *name) {
    printf("\n=== HAPPY FARMER: %s ===\n", name);
    puts("[1] Check time");
    puts("[2] Work / advance time");
    puts("[3] Show inventory");
    puts("[4] Put an item into a slot");
    puts("[5] Drop an item");
    puts("[6] Reverse pockets (variant 3)");
    puts("[7] Find item by name");
    puts("[8] Save diary entry");
    puts("[9] Search encyclopedia (variant 3)");
    puts("[0] Exit");
}

int main(void) {
    int current_day = 1;
    int current_hour = START_HOUR;
    int inventory[INVENTORY_SIZE] = {1, 2, 3};
    char names[ITEM_TYPES][ITEM_NAME_LEN];
    char farmer[FARMER_NAME_LEN] = "Farmer";
    ensure_sample_files();
    load_items(names);
    char entered[FARMER_NAME_LEN];
    if (read_line("Enter farmer's name: ", entered, sizeof(entered)) && entered[0]) {
        snprintf(farmer, sizeof(farmer), "%s", entered);
    }
    int running = 1;
    while (running) {
        print_menu(farmer);
        int choice;
        if (!read_int("Choose: ", 0, 9, &choice)) break;
        switch (choice) {
            case 0:
                running = 0;
                break;
            case 1:
                show_time(current_day, current_hour);
                break;
            case 2:
                work_hours(&current_day, &current_hour);
                break;
            case 3:
                show_inventory(inventory, names);
                break;
            case 4: {
                int slot, id;
                if (!read_int("Slot (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) {
                    running = 0;
                    break;
                }
                if (!read_int("Item ID (0-9): ", 0, ITEM_TYPES - 1, &id)) {
                    running = 0;
                    break;
                }
                inventory[slot] = id;
                puts("Item added.");
                break;
            }
            case 5: {
                int slot;
                if (!read_int("Slot (0-9): ", 0, INVENTORY_SIZE - 1, &slot)) {
                    running = 0;
                    break;
                }
                inventory[slot] = 0;
                puts("Slot cleared.");
                break;
            }
            case 6:
                reverse_inventory(inventory, names);
                break;
            case 7:
                find_item(inventory, names);
                break;
            case 8:
                write_diary(farmer, current_day, current_hour, inventory, names);
                break;
            case 9:
                search_encyclopedia();
                break;
            default:
                puts("Unknown option.");
                break;
        }
    }
    puts("Goodbye!");
    return 0;
}
