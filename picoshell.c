#include <unistd.h>     // fork, execvp, pipe, dup2, close
#include <sys/types.h>  // pid_t
#include <sys/wait.h>   // wait, WIFEXITED, WEXITSTATUS
#include <stdlib.h>     // exit
#include <stdio.h>

//CREA  UN PROCESO POR CADA COMANDO Y CONECTA SU SALIDA CON LA ENTRADA DEL SIGUIENTE MEDIANTE PIPES
// fd[2] --->pipe nuevo
// despies de pipe(fd) tenemos fd[0] lectura y fd[1] escritura
//in_fd es el pipe anterior
// echo hola | cat | wc
// i  = 0, 1, 2 es el cmds
int picoshell(char **cmds[])
{
	int i = 0, in_fd = 0, fd[2], pid, status;

	while(cmds[i]){ //recorremos todos los comandos
		//CREAR PIPE, solo necesita echo y cat, wc va directo 
		//ultimo comando no necesita pipe
		if(cmds[i + 1] && pipe(fd) < 0)
			return 1;
		//CREA UN HIJO
		if((pid = fork()) < 0)
			return 1;
		//si soy el hijo 
		if(pid == 0){
			if(in_fd != 0){ // en la segunda vuelta entra aqui
				dup2(in_fd, 0); //cat ahora lee del pipe
				close(in_fd);
			}
			if(cmds[i + 1]){
				dup2(fd[1], 1);
				close(fd[0]);
				close(fd[1]);
			}
			execvp(cmds[i][0], cmds[i]);
			exit(1);
		}
		if(in_fd != 0)
				close(in_fd);
		if(cmds[i + 1]){
			close(fd[1]); //cierra el echo el no escribre
			in_fd = fd[0]; //guarda la lectura del pipe para el siguiente cmd
		}
		i++;
	}
	while(wait(&status) > 0)
		if(!WIFEXITED(status) || WEXITSTATUS(status))
			return 1;
	return 0;
}
int main(void)
{
	char *cmd1[] = {"echo", "hola", NULL};
	char *cmd2[] = {"cat", NULL};
	char **cmds[] = {cmd1, cmd2, NULL};
	int result = picoshell(cmds);
	printf("resultado %d\n", result); //para saber si hay algun error, 0 todo ok 
}
// ls level-1 | grep picoshell

// El resultado de ls se pasa como entrada a grep.

// Las funciones clave

// fork() — duplica el proceso. Crea un proceso hijo que es una copia exacta del padre. Devuelve:

// 0 al hijo
// el PID del hijo al padre

// execvp() — ejecuta un programa. El proceso hijo se convierte en ls o grep. Si funciona no vuelve nunca.

// pipe(fd) — crea un tubo con dos extremos:

// fd[0] → entrada (leer)
// fd[1] → salida (escribir)

// dup2(a, b) — redirige. dup2(fd[1], 1) hace que la salida estándar (pantalla) vaya al pipe en vez de a la pantalla.

// El flujo paso a paso
// Iteración 1 — ejecuta "ls level-1"
//   - crea pipe: fd[0] y fd[1]
//   - fork → hijo ejecuta ls
//   - hijo redirige su salida a fd[1] (en vez de pantalla)
//   - padre guarda fd[0] como in_fd para la siguiente iteración

// Iteración 2 — ejecuta "grep picoshell"
//   - fork → hijo ejecuta grep
//   - hijo redirige su entrada desde in_fd (fd[0] del pipe anterior)
//   - grep lee lo que ls escribió
//   - no hay más comandos → la salida va a la pantalla normal
// La variable in_fd

// Es el hilo conductor entre iteraciones:

// in_fd = 0      // al principio → stdin normal
// in_fd = fd[0]  // después del primer comando → lee del pipe

// Cada comando hijo recibe como entrada la salida del comando anterior.

// El wait del final
// c
// while (wait(&status) > 0)
//     if (!WIFEXITED(status) || WEXITSTATUS(status))
//         return 1;

// El padre espera a que todos los hijos terminen. Si alguno falla devuelve 1.

//[ls level-1] → fd[1] → fd[0] → [grep picoshell] → pantalla

//stdin   0  ENTRADA  read
//stdout  1  SALIDA  printf
//stdder  2  ERRORES