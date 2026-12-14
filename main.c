#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "structs.h"

extern void ensure_default_admin(void);
extern int login_user(User *logged_in_user);
extern void add_staff_user(void);

extern void patient_portal_menu(void);
extern void add_opp_record(void);
extern void view_opp_profile(void);

extern void add_doctor(void);
extern void list_doctors(void);
extern void view_doctor_schedule(void);
extern void setup_ward_beds(void);
extern void view_bed_availability(void);
extern void search_patient(void);
extern void update_or_archive_patient(void);
extern void view_appointments(void);
extern void view_hospital_reports(void);

extern void register_patient(void);
extern void book_appointment_and_queue(void);
extern void allocate_bed(void);
extern void generate_patient_bill(void);
extern void discharge_patient(void);

extern void call_next_patient_in_queue(void);

static int read_menu_choice(int min_val, int max_val) {
    char buf[64];
    int choice;
    while (1) {
        printf("Enter choice (%d-%d): ", min_val, max_val);
        if (fgets(buf, sizeof(buf), stdin) != NULL && sscanf(buf, "%d", &choice) == 1) {
            if (choice >= min_val && choice <= max_val) {
                return choice;
            }
        }
        printf("Invalid input! Please enter a number between %d and %d.\n", min_val, max_val);
    }
}

static void admin_menu(const User *user) {
    int ch;
    do {
        printf("\n================ ADMIN MENU (%s) ================\n", user->username);
        printf("1. Add Staff Account\n");
        printf("2. Add Doctor\n");
        printf("3. List All Doctors\n");
        printf("4. View Doctor Schedule\n");
        printf("5. Setup Ward / Cabin / ICU Beds\n");
        printf("6. View Bed Availability\n");
        printf("7. Search Patient\n");
        printf("8. Update / Archive Patient\n");
        printf("9. View All Appointments\n");
        printf("10. View Hospital Reports\n");
        printf("0. Logout\n");

        ch = read_menu_choice(0, 10);
        switch (ch) {
            case 1: add_staff_user(); break;
            case 2: add_doctor(); break;
            case 3: list_doctors(); break;
            case 4: view_doctor_schedule(); break;
            case 5: setup_ward_beds(); break;
            case 6: view_bed_availability(); break;
            case 7: search_patient(); break;
            case 8: update_or_archive_patient(); break;
            case 9: view_appointments(); break;
            case 10: view_hospital_reports(); break;
            case 0: printf("Logging out...\n"); break;
        }
    } while (ch != 0);
}

static void receptionist_menu(const User *user) {
    int ch;
    do {
        printf("\n============= RECEPTIONIST MENU (%s) =============\n", user->username);
        printf("1. Register Patient\n");
        printf("2. Search Patient\n");
        printf("3. View Doctor Schedule\n");
        printf("4. Book Appointment and Queue\n");
        printf("5. View Appointments\n");
        printf("6. View Bed Availability\n");
        printf("7. Allocate Bed\n");
        printf("8. Update / Archive Patient\n");
        printf("9. Generate Patient Bill\n");
        printf("10. Discharge Patient\n");
        printf("11. View OPD Profile\n");
        printf("0. Logout\n");

        ch = read_menu_choice(0, 11);
        switch (ch) {
            case 1: register_patient(); break;
            case 2: search_patient(); break;
            case 3: view_doctor_schedule(); break;
            case 4: book_appointment_and_queue(); break;
            case 5: view_appointments(); break;
            case 6: view_bed_availability(); break;
            case 7: allocate_bed(); break;
            case 8: update_or_archive_patient(); break;
            case 9: generate_patient_bill(); break;
            case 10: discharge_patient(); break;
            case 11: view_opp_profile(); break;
            case 0: printf("Logging out...\n"); break;
        }
    } while (ch != 0);
}

static void doctor_menu(const User *user) {
    int ch;
    do {
        printf("\n=============== DOCTOR MENU (%s) ===============\n", user->username);
        printf("1. Call Next Patient in Queue\n");
        printf("2. Search Patient\n");
        printf("3. View OPD Profile\n");
        printf("4. Add OPD Record\n");
        printf("5. View Doctor Schedule\n");
        printf("6. View Bed Availability\n");
        printf("0. Logout\n");

        ch = read_menu_choice(0, 6);
        switch (ch) {
            case 1: call_next_patient_in_queue(); break;
            case 2: search_patient(); break;
            case 3: view_opp_profile(); break;
            case 4: add_opp_record(); break;
            case 5: view_doctor_schedule(); break;
            case 6: view_bed_availability(); break;
            case 0: printf("Logging out...\n"); break;
        }
    } while (ch != 0);
}

int main(void) {
    ensure_default_admin();

    int main_choice;
    do {
        printf("\n========================================================\n");
        printf("   LOGIC 3 - HOSPITAL MANAGEMENT SYSTEM (CSE 1290)\n");
        printf("========================================================\n");
        printf("1. Staff Login\n");
        printf("2. Patient Login\n");
        printf("3. Exit Program\n");

        main_choice = read_menu_choice(1, 3);

        if (main_choice == 1) {
            User logged_in_user;
            memset(&logged_in_user, 0, sizeof(User));
            if (login_user(&logged_in_user)) {
                if (logged_in_user.role == 1) {
                    admin_menu(&logged_in_user);
                } else if (logged_in_user.role == 2) {
                    receptionist_menu(&logged_in_user);
                } else if (logged_in_user.role == 3) {
                    doctor_menu(&logged_in_user);
                } else {
                    printf("Unknown role.\n");
                }
            }
        } else if (main_choice == 2) {
            patient_portal_menu();
        } else if (main_choice == 3) {
            printf("Exiting program...\n");
        }
    } while (main_choice != 3);

    return 0;
}
