/***********************************
 * Name: Rusty Trim                *
 * Class: CSCI 434, Spring 2026    *
 * Assignment: Password Checker    *
 * Due Date: February 13, 2026     *
 * Last Modified: February 12, 2026 *
 ***********************************/
#include <ncurses.h>
#include <stdio.h>
#include <string.h>

// Define constants
#define USERNAME_MAX_LEN 9
#define PASSWORD_MAX_LEN 32
#define HASHED_PASS_MAX_LEN 128
#define LINE_LEN 100
#define CMD_MAX_LEN 128

/************************************************
 * Function: hash_password                      *
 * Author: Rusty Trim                           *
 * Purpose: Hash the password for security.     *
 * Parameters: password, out                    *
 *   password: The password to hash.            *
 *   out: The output for the hashed password.   *
 * Return Value: Nothing                        *
 * Last Modified: February 11, 2026             *
 ************************************************/
void hash_password(const char *password, char *out, unsigned int out_size)
{
    FILE *pipe;
    char cmd[CMD_MAX_LEN];

    snprintf(cmd, sizeof(cmd), "echo '%s' | sha256sum | awk '{print $1}'",
             password);
    pipe = popen(cmd, "r");

    if (pipe == NULL)
    {
        out[0] = '\0';
        return;
    }

    if (fgets(out, out_size, pipe) == NULL)
    {
        out[0] = '\0';
    }
    else
    {
        out[strcspn(out, "\r\n")] = '\0';
    }

    pclose(pipe);
}

int main()
{
    // Initialize variables
    char username[USERNAME_MAX_LEN] = "\0";
    char password[PASSWORD_MAX_LEN] = "\0";
    char stored_hashed_password[HASHED_PASS_MAX_LEN] = "\0";
    char hashed_password[HASHED_PASS_MAX_LEN] = "\0";
    char cmd[CMD_MAX_LEN] = "\0";
    unsigned int attempt = 0;
    unsigned int status = 0;

    FILE *pipe = NULL;
    char line[LINE_LEN] = "\0";

    bool user_found = false;

    // Initialize ncurses.
    initscr();

    // Refresh ncurses screen.
    refresh();

    // Introduce user.
    printw("Enter your credentials to login!\n");
    printw("Note: usernames are limited to %u characters and passwords are "
           "limited to %u characters. Any longer text will be truncated to fit "
           "these limits.\n",
           USERNAME_MAX_LEN - 1, PASSWORD_MAX_LEN - 1);

    // Prompt user to enter username
    printw("username: ");
    refresh();
    echo();

    // Truncate any extra text to prevent buffer overflows.
    getnstr(username, USERNAME_MAX_LEN - 1);

    snprintf(cmd, sizeof(cmd), "grep -m 1 -E '^%s:' passwd.txt", username);
    pipe = popen(cmd, "r");

    if (pipe == NULL)
    {
        pclose(pipe);
        printw("Failed to extract password from passwd.txt file\n");
        endwin();
        return -1;
    }

    if(fgets(line, sizeof(line), pipe) != NULL)
    {
        strtok(line, ":");
        snprintf(hashed_password, sizeof(hashed_password), "%s", strtok(NULL, ":"));
        // Strip new lines
        hashed_password[strcspn(hashed_password, "\r\n")] = '\0';

        // User was found!
        user_found = true;
    }

    if (!user_found)
        status = 1;

    // Ask user to enter password for account
    for (; attempt < 3; attempt++)
    {
        // Empty string on each attempt.
        password[0] = '\0';

        printw("password: ");
        refresh();
        noecho();
        // Truncate any extra text to prevent buffer overflows.
        getnstr(password, PASSWORD_MAX_LEN - 1);

        // If user is found, hash the input password and compare them.
        if (user_found)
        {
            hash_password(password, stored_hashed_password, sizeof(stored_hashed_password));

            if (strcmp(stored_hashed_password, hashed_password) != 0)
            {
                if (attempt == 2 && status != 1)
                    status = 2;

                continue;
            }
            else
                break;
        }
    }

    // Print the status of the login.
    switch (status)
    {
    case 0:
        printw("The password was correct!\n");
        break;
    case 1:
        printw("An unknown user was entered.\n");
        break;
    case 2:
        printw("Too many incorrect password guesses.\n");
        break;
    }

    // End ncurses after input.
    printw("Press any character to end the process.\n");
    getch();
    endwin();

    // Close the pipe when finished.
    pclose(pipe);

    return 0;
}
