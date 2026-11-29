#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int lower_limit;
int upper_limit;

void print_the_range(int lower, int upper) {
    printf("The bomb number is in range (%d, %d)\n", lower, upper);
}

void judge_the_bomb(int bomb_number) {
    int chosen_number;

    while (1) {
        printf("Choose a number within the range: ");
        if (scanf("%d",&chosen_number) != 1) {
            printf("Invalid input. Please enter a valid number.\n");
            while (getchar() != '\n'); // Clear the input buffer
            continue;
        }

        if (chosen_number <= lower_limit || chosen_number >= upper_limit) {
            printf("The chosen number must be within the range of (%d, %d). Please try again.\n", lower_limit, upper_limit);
            continue;
        }

        if (chosen_number == bomb_number) {
            printf("You have hit the bomb %d!. GAME OVER!\n", bomb_number);
            break;
        } else{
            printf("You have not hit the bomb. Keep playing!\n");
            if (chosen_number < bomb_number) {
                lower_limit = chosen_number;
                print_the_range(lower_limit, upper_limit);
            } else {
                upper_limit = chosen_number;
                print_the_range(lower_limit, upper_limit);
            }
        }
    }
}

void plant_the_bomb(int lower, int upper) {
    int bomb_number = (rand() % (upper - 1 - (lower + 1) + 1)) + (lower + 1);
    printf("Bomb has been planted! You will choose a number within that range. GAME START!\n");
    judge_the_bomb(bomb_number);
}

void check_input_validity() {
    while (1) {
        printf("Choose a number for a lower_limit: ");
        if (scanf("%d", &lower_limit) != 1) {
            printf("Invalid input. Please enter a valid number.\n");
            while(getchar() != '\n');
            continue;
        }

        printf("Choose a number for an upper_limit: ");
        if (scanf("%d", &upper_limit) != 1) {
            printf("Invalid input. Please enter a valid number.\n");
            while(getchar() != '\n');
            continue;
        }

        if (lower_limit >= upper_limit) {
            printf("The lower limit must be less than the upper limit. Please try again.\n");
            continue;
        }
        if (upper_limit - lower_limit < 3) {
            printf("The difference between the limits must be at least 3. Please try again.\n");
            continue;
        }
        break;
    }
    printf("You have selected the range of (%d, %d)\n", lower_limit, upper_limit);
}
int main() {
    srand(time(NULL));
    check_input_validity();
    plant_the_bomb(lower_limit, upper_limit);

    return 0;
}