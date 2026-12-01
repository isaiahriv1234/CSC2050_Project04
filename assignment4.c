#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(int argc, char *argv[]) {

	//check for input file and process limit
	if (argc != 3) {
		return 1;
	}

	//convert process limit from string to int
	char *endptr;
	int maxProcess = strtol(argv[2], &endptr, 10);

	//check that limit is pos int
	if (*endptr != '\0' || maxProcess <= 0) {
		printf("Error: process limit must be positive integer\n");
		return 1;
	}

	//open the download file
	FILE *fp = fopen(argv[1], "r");

	if (fp == NULL) {
		printf("Error");
		return 1;
	}

	char *line = NULL;
	size_t line_size = 0;

	//track input line and number of active children
	int line_number = 0;
	int active_children = 0;
	int error = 0;

	//read one download request at a time
	while (getline(&line, &line_size, fp) != -1) {
		line_number++;

		char *filename = line;
		char *url;
		char *time_limit;
		char *seperator;
		char *newline;

		//remove newline at end of line
		newline = strchr(line, '\n');

		if (newline != NULL) {
			*newline = '\0';
		}

		//find space after filename
		seperator = strchr(line, ' ');

		if (seperator == NULL) {
			printf("Error: invalid download request");
		} else {
			//end filename and point to url
			*seperator = '\0';
			url = seperator + 1;

			//look for space after URL
			seperator = strchr(url, ' ');

			if (seperator != NULL) {
				*seperator = '\0';
				time_limit = seperator + 1;
			} else {
				//no time limit for this request
				time_limit = NULL;
			}

			//if limit is reached, wait for one child
			if (active_children >= maxProcess) {
				if (wait(NULL) == -1) {
					perror("wait");
					error = 1;
					break;
				}

				active_children--;
			}

			pid_t child = fork();

			if (child < 0) {
				perror("fork");
				error = 1;
				break;
			}

			if (child == 0) {
				//run curl with or without time limit
				if (time_limit != NULL) {
					execlp("curl", "curl", "-m", time_limit, "-o", filename, "-s", url, (char *)0);
				} else {
					execlp("curl", "curl", "-o", filename, "-s", url, (char *)0);
				}

				//runs only if execlp fails
				perror("execlp");
				free(line);
				fclose(fp);
				return 1;
			}

			printf("process %d processing line #%d\n", child, line_number);

			active_children++;
		}
	}

	//wait for any children still running
	while (active_children > 0) {
		if (wait(NULL) == -1) {
			perror("wait");
			error = 1;
			break;
		}

		active_children--;
	}

	free(line);
	fclose(fp);

	return error;
}
