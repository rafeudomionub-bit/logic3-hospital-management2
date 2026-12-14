#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

#ifndef FILE_USERS
#define FILE_USERS "users.dat"
#endif

static void trim_newline_auth(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

static void read_line_auth(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) != NULL) {
        trim_newline_auth(buf);
    } else if (size > 0) {
        buf[0] = '\0';
    }
}

static int read_int_auth(const char *prompt, int minVal, int maxVal) {
    char line[64];
    int val;
    while (1) {
        if (prompt && prompt[0] != '\0') {
            printf("%s", prompt);
        }
        if (fgets(line, sizeof(line), stdin) != NULL) {
            if (sscanf(line, "%d", &val) == 1 && val >= minVal && val <= maxVal) {
                return val;
            }
        }
        printf("Invalid input! Enter a number between %d and %d.\n", minVal, maxVal);
    }
}

static int user_exists_auth(const char *id, const char *username) {
    FILE *fp = fopen(FILE_USERS, "rb");
    if (!fp) {
        return 0;
    }

    User existing;
    while (fread(&existing, sizeof(User), 1, fp) == 1) {
        if (strcmp(existing.id, id) == 0 || strcmp(existing.username, username) == 0) {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

void ensure_default_admin(void) {
    FILE *fp = fopen(FILE_USERS, "rb");
    if (fp) {
        User u;
        int hasAny = 0;
        while (fread(&u, sizeof(User), 1, fp) == 1) {
            hasAny = 1;
            break;
        }
        fclose(fp);
        if (hasAny) {
            return;
        }
    }

    User admin;
    memset(&admin, 0, sizeof(User));
    snprintf(admin.id, sizeof(admin.id), "ADM-01");
    snprintf(admin.fullName, sizeof(admin.fullName), "System Administrator");
    snprintf(admin.username, sizeof(admin.username), "admin");
    snprintf(admin.password, sizeof(admin.password), "1234");
    admin.role = 1;
    admin.active = 1;

    FILE *wfp = fopen(FILE_USERS, "ab");
    if (wfp) {
        fwrite(&admin, sizeof(User), 1, wfp);
        fclose(wfp);
    }
}

int login_user(User *logged_in_user) {
    char user[64];
    char pass[64];

    printf("\n=== HOSPITAL LOGIN ===\n");
    read_line_auth("Username: ", user, sizeof(user));
    read_line_auth("Password: ", pass, sizeof(pass));

    FILE *fp = fopen(FILE_USERS, "rb");
    if (!fp) {
        printf("Error: User database not found.\n");
        return 0;
    }

    User u;
    while (fread(&u, sizeof(User), 1, fp) == 1) {
        if (u.active && strcmp(u.username, user) == 0 && strcmp(u.password, pass) == 0) {
            if (logged_in_user) {
                *logged_in_user = u;
            }
            fclose(fp);
            printf("Login successful! Welcome, %s.\n", u.fullName);
            return 1;
        }
    }

    fclose(fp);
    printf("Invalid username or password!\n");
    return 0;
}

void add_staff_user(void) {
    User newUser;
    memset(&newUser, 0, sizeof(User));

    printf("\n--- ADD STAFF ACCOUNT ---\n");

    read_line_auth("Enter Staff ID: ", newUser.id, sizeof(newUser.id));
    if (strlen(newUser.id) == 0) {
        printf("Staff ID cannot be empty.\n");
        return;
    }

    read_line_auth("Enter Full Name: ", newUser.fullName, sizeof(newUser.fullName));
    if (strlen(newUser.fullName) == 0) {
        printf("Full Name cannot be empty.\n");
        return;
    }

    read_line_auth("Enter Username: ", newUser.username, sizeof(newUser.username));
    if (strlen(newUser.username) == 0) {
        printf("Username cannot be empty.\n");
        return;
    }

    if (user_exists_auth(newUser.id, newUser.username)) {
        printf("Error: A staff account with this ID or Username already exists.\n");
        return;
    }

    read_line_auth("Enter Password: ", newUser.password, sizeof(newUser.password));
    if (strlen(newUser.password) == 0) {
        printf("Password cannot be empty.\n");
        return;
    }

    printf("Select Role (1 = Admin, 2 = Receptionist, 3 = Doctor): ");
    newUser.role = read_int_auth("", 1, 3);
    newUser.active = 1;

    FILE *fp = fopen(FILE_USERS, "ab");
    if (!fp) {
        printf("Error: Unable to open %s for writing.\n", FILE_USERS);
        return;
    }

    if (fwrite(&newUser, sizeof(User), 1, fp) == 1) {
        printf("Staff account added successfully! (ID: %s | Username: %s)\n",
               newUser.id, newUser.username);
    } else {
        printf("Error: Failed to save staff account.\n");
    }

    fclose(fp);
}
