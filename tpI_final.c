/* URL del repositorio: https://github.com/gattibenja/BotGatti */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>
#include <ctype.h> // Para tolower

struct memory {
	char *response;
	size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = size * nmemb;
	struct memory *mem = clientp;
	
	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if(!ptr) return 0;
	
	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;
	
	return realsize;
}

// Funcion para pasar a minusculas
void a_minusculas(char *str) {
	for(int i = 0; str[i]; i++){
		str[i] = tolower(str[i]);
	}
}

int main(int argc, char *argv[])
{
	char token[100];
	FILE *token_file;
	long long int offset = 0;
	
	if (argc != 2) {
		printf("Error: Debe pasar la ruta al archivo del token como argumento.\n");
		return 1;
	}
	
	token_file = fopen(argv[1], "r");
	if (token_file == NULL) {
		printf("Error: No se pudo abrir el archivo de token %s\n", argv[1]);
		return 1;
	}
	
	if (fgets(token, sizeof(token), token_file) == NULL) {
		printf("Error: No se pudo leer el token.\n");
		fclose(token_file);
		return 1;
	}
	fclose(token_file);
	token[strcspn(token, "\n")] = 0;
	
	CURL *curl;
	CURLcode res;
	curl = curl_easy_init();
	
	if(!curl) {
		printf("Error iniciando curl\n");
		return 1;
	}
	
	printf("Bot iniciado. Esperando mensajes...\n");
	
	while(1) {
		struct memory chunk = {0};
		char url_get[512];
		
		
		sprintf(url_get, "https://api.telegram.org/bot%s/getUpdates?offset=%lld", token, offset);
		
		curl_easy_setopt(curl, CURLOPT_URL, url_get);
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
		
		res = curl_easy_perform(curl);
		
		if (res != 0) {
			printf("Error curl: %d\n", res);
		} else {
			char *p_result = strstr(chunk.response, "\"result\":[{\"update_id\"");
			//printf("%s", p_result);
			
			if (p_result != NULL) {
				
				
				long long int update_id = 0;
				long long int chat_id = 0;
				long long int date = 0;
				char first_name[100] = {0};
				char text[512] = {0};
				char text_to_send[512] = {0};
				char text_lower[512] = {0}; 
				
				
				char *p_update_id = strstr(p_result, "\"update_id\":");
				if(p_update_id) sscanf(p_update_id, "\"update_id\":%lld", &update_id);
				
				
				char *p_chat = strstr(p_result, "\"chat\":{");
				if(p_chat) {
					char *p_chat_id = strstr(p_chat, "\"id\":");
					if(p_chat_id) sscanf(p_chat_id, "\"id\":%lld", &chat_id);
				}
				
				//char *p_message = strstr(p_result, "\"message\":{");
				char *p_from = strstr(p_result, "\"from\":");
				
			
				if(p_from){
					
					char *p_name_tag = strstr(p_from, "\"first_name\":");
					
					if(p_name_tag) {
						// Buscamos los dos puntos ':'
						char *p_colon = strchr(p_name_tag, ':');
						
						if (p_colon) {
							
							char *p_comilla = strchr(p_colon, '\"');
							
							if (p_comilla) {
								
								p_comilla++; 
						
								sscanf(p_comilla, "%[^\"]", first_name);
							}
						}
					}
				}
				
				char *p_text = strstr(p_result, "\"text\":\"");
				if(p_text) sscanf(p_text, "\"text\":\"%[^\"]\"", text);
				
				char *p_date = strstr(p_result, "\"date\":");
				if(p_date) sscanf(p_date, "\"date\":%lld", &date);
				
				if (update_id != 0) {
					offset = update_id + 1;
					
					printf("Mensaje recibido: '%s' | ID Chat: %lld\n", text, chat_id);
				}
				
				// Logica de respuesta
				if (text[0] != 0) {
					strcpy(text_lower, text);
					a_minusculas(text_lower);
					
					//log
					FILE *log = fopen("bot_log.txt", "a");
					if(log) {
						fprintf(log, "RECV: %lld, %s, %s\n", date, first_name, text);
						fclose(log);
					}
					
					if (strstr(text_lower, "hola") != NULL) {
						sprintf(text_to_send, "Hola, %s!", first_name);
					} else if (strstr(text_lower, "chau") != NULL) {
						sprintf(text_to_send, "Chau!");
					}
				}
				
				if (text_to_send[0] != 0 && chat_id != 0) {
					char encoded_text[1024] = {0};
					char url_send[2048];
					int i = 0, j = 0;
					
					while(text_to_send[i] != '\0') {
						if (text_to_send[i] == ' ') {
							encoded_text[j++] = '%'; encoded_text[j++] = '2'; encoded_text[j++] = '0';
						} else {
							encoded_text[j++] = text_to_send[i];
						}
						i++;
					}
					encoded_text[j] = '\0';
					
					sprintf(url_send, "https://api.telegram.org/bot%s/sendMessage?chat_id=%lld&text=%s", token, chat_id, encoded_text);
					
					CURL *curl_send = curl_easy_init();
					if(curl_send) {
						struct memory chunk_send = {0};
						curl_easy_setopt(curl_send, CURLOPT_URL, url_send);
						curl_easy_setopt(curl_send, CURLOPT_WRITEFUNCTION, cb);
						curl_easy_setopt(curl_send, CURLOPT_WRITEDATA, (void *)&chunk_send);
						
						res = curl_easy_perform(curl_send);
						
						if(res == 0) {
							printf("DEBUG -> Respuesta enviada: %s\n", text_to_send);
							FILE *log_sent = fopen("bot_log.txt", "a");
							if(log_sent) {
								fprintf(log_sent, "SEND: %lld, BOT, %s\n", date, text_to_send);
								fclose(log_sent);
							}
						} else {
							printf("Error enviando mensaje: %d\n", res);
						}
						
						if(chunk_send.response) free(chunk_send.response);
						curl_easy_cleanup(curl_send);
					}
				}
			}
		}
		printf("%s\n", chunk.response); 
		if(chunk.response) free(chunk.response);
		sleep(2);
	}
	
	curl_easy_cleanup(curl);
	return 0;
}
