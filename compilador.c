#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

#define PRIME_NUM 211 // número primo para reduzir colisões

// ##########################
// tipos do analisador lexico
// código interno para atomos
typedef enum{
    ERRO,
    IDENTIFICADOR,
    CONSTINT,
    CONSTCHAR,
    COMENTARIO,
    OP_SOMA,
    OP_SUBT,
    OP_MULT,
    OP_DIVD,
    ASSIGNMENT,
    PONTO_VIRGULA,
    VIRGULA,
    DOIS_PONTOS,
    PONTO,
    LEFT_PARENTHESE,
    RIGHT_PARENTHESE,
    DIFERENTE,
    MENOR,
    MENOR_IGUAL,
    MAIOR_IGUAL,
    MAIOR,
    IGUAL,
    PROGRAM,
    BEGIN,
    END,
    VAR,
    INTEGER,
    CHAR,
    BOOLEAN,
    READ,
    WRITE,
    IF,
    THEN,
    ELSE,
    WHILE,
    DO,
    DIV,
    OR,
    AND,
    NOT,
    TRUE,
    FALSE,
    EOS
}TAtomo;

// estrutura para retorno da funcao obter_atomo()
typedef struct{
    TAtomo atomo;
    int linha;
    union{
        int numero;
        char id[16];
        char ch;
    }atributo;
}TInfoAtomo;

// ##########################
// variaveis globais do analisador lexico
// 
char *buffer;
int nLinha;
int buffer_size;
int buffer_pos;
// ##########################

// variaveis globais ASDR
TAtomo lookahead;
TInfoAtomo infoAtomo;

// nomes para LISTAGEM (casam com o PDF)


// nomes para ERRO (símbolos literais funcionam melhor nos [ ] do erro)
static const char *nomeTokenErro[] = {
    "erro lexico", "identifier", "constint", "constchar", "comentario",
    "+", "-", "*", "/ ou div", ":=", ";", ",", ":", ".", "(", ")",
    "<>", "<", "<=", ">=", ">", "=", "program", "begin", "end", "var",
    "integer", "char", "boolean", "read", "write", "if", "then", "else",
    "while", "do", "div", "or", "and", "not", "true", "false", "EOS"
};

// tabela hash de símbolos
typedef struct _TNo{
    char ID[16];
    int endereco;
    struct _TNo *prox;
}TNo;

typedef struct {
    TNo *entradas[PRIME_NUM];
    int len;
}TTabelaSimbolos;

TTabelaSimbolos tabela;

void inicializa_tabela_simbolos(TTabelaSimbolos *tabela);

// ##########################
// funcoes do analisador lexico
TInfoAtomo obter_atomo();
void reconhece_constint(TInfoAtomo *infoAtomo);
void reconhece_constchar(TInfoAtomo *infoAtomo);
void reconhece_identifier(TInfoAtomo *infoAtomo);
void reconhece_comentario(TInfoAtomo *infoAtomo);
int carregar_arquivo(char *nome_arquivo);
// ##########################

// funcoes do ASDR
void consome(TAtomo atomo);
void pular_comentarios();

// prototipos das funcoes da gramatica
void program();
void block();
void variable_declaration_part();
void variable_declaration();
void type();
void statement_part();
void statement();
void assignment_statement();
void read_statement();
void write_statement();
void if_statement();
void while_statement();
void expression();
void relational_operator();
void simple_expression();
void adding_operator();
void term();
void multiplying_operator();
void factor();

int main(int argc, char *argv[]){
    if (argc != 2) {
        printf("Uso: %s <arquivo>\n", argv[0]);
        return 1;
    }
    
    if (!carregar_arquivo(argv[1])) {
        printf("Erro ao abrir arquivo: %s\n", argv[1]);
        return 1;
    }
    
    nLinha = 1;
    buffer_pos = 0;

    inicializa_tabela_simbolos(&tabela);

    infoAtomo = obter_atomo();
    lookahead = infoAtomo.atomo;
    pular_comentarios();

    program();
    consome(PONTO);
    consome(EOS);

    free(buffer);
    return 0;
}

//##############################
// Analisador Lexico
//##############################

int carregar_arquivo(char *nome_arquivo) {
    FILE *arquivo = fopen(nome_arquivo, "r");
    if (!arquivo) return 0;
    
    fseek(arquivo, 0, SEEK_END);
    buffer_size = ftell(arquivo);
    fseek(arquivo, 0, SEEK_SET);
    
    buffer = malloc(buffer_size + 1);
    if (!buffer) {
        fclose(arquivo);
        return 0;
    }
    
    // lendo o conteúdo do arquivo para o buffer
    size_t bytes_lidos = fread(buffer, 1, buffer_size, arquivo);
    buffer[bytes_lidos] = '\0';
    buffer_size = bytes_lidos;
    
    fclose(arquivo);
    return 1;
}

// obter o próximo átomo
TInfoAtomo obter_atomo(){
    TInfoAtomo infoAtomo;
    infoAtomo.atomo = ERRO;
    infoAtomo.linha = nLinha;

    // Pular delimitadores
    while (buffer_pos < buffer_size && 
           (buffer[buffer_pos] == ' ' || buffer[buffer_pos] == '\t' || 
            buffer[buffer_pos] == '\r' || buffer[buffer_pos] == '\n')) {
        if (buffer[buffer_pos] == '\n') {
            nLinha++;
        }
        buffer_pos++;
    }

    // final do buffer?
    if (buffer_pos >= buffer_size) {
        infoAtomo.atomo = EOS;
        return infoAtomo;
    }

    infoAtomo.linha = nLinha;

    // Comentários
    if (buffer[buffer_pos] == '(' && buffer_pos + 1 < buffer_size && buffer[buffer_pos + 1] == '*') {
        reconhece_comentario(&infoAtomo);
    }
    // Números
    else if (isdigit(buffer[buffer_pos])) {
        reconhece_constint(&infoAtomo);
    }
    // Identificadores
    else if (isalpha(buffer[buffer_pos]) || buffer[buffer_pos] == '_') {
        reconhece_identifier(&infoAtomo);
    }
    // Constantes de caractere
    else if (buffer[buffer_pos] == '\'') {
        reconhece_constchar(&infoAtomo);
    }
    // Operadores e símbolos
    else if (buffer[buffer_pos] == '+') {
        buffer_pos++;
        infoAtomo.atomo = OP_SOMA;
    }
    else if (buffer[buffer_pos] == '-') {
        buffer_pos++;
        infoAtomo.atomo = OP_SUBT;
    }
    else if (buffer[buffer_pos] == '*') {
        buffer_pos++;
        infoAtomo.atomo = OP_MULT;
    }
    else if (buffer[buffer_pos] == ':') {
        buffer_pos++;
        if (buffer_pos < buffer_size && buffer[buffer_pos] == '=') {
            buffer_pos++;
            infoAtomo.atomo = ASSIGNMENT;
        } else {
            infoAtomo.atomo = DOIS_PONTOS;
        }
    }
    else if (buffer[buffer_pos] == ';') {
        buffer_pos++;
        infoAtomo.atomo = PONTO_VIRGULA;
    }
    else if (buffer[buffer_pos] == ',') {
        buffer_pos++;
        infoAtomo.atomo = VIRGULA;
    }
    else if (buffer[buffer_pos] == '.') {
        buffer_pos++;
        infoAtomo.atomo = PONTO;
    }
    else if (buffer[buffer_pos] == '(') {
        buffer_pos++;
        infoAtomo.atomo = LEFT_PARENTHESE;
    }
    else if (buffer[buffer_pos] == ')') {
        buffer_pos++;
        infoAtomo.atomo = RIGHT_PARENTHESE;
    }
    else if (buffer[buffer_pos] == '<') {
        buffer_pos++;
        if (buffer_pos < buffer_size) {
            if (buffer[buffer_pos] == '>') {
                buffer_pos++;
                infoAtomo.atomo = DIFERENTE;
            } else if (buffer[buffer_pos] == '=') {
                buffer_pos++;
                infoAtomo.atomo = MENOR_IGUAL;
            } else {
                infoAtomo.atomo = MENOR;
            }
        } else {
            infoAtomo.atomo = MENOR;
        }
    }
    else if (buffer[buffer_pos] == '>') {
        buffer_pos++;
        if (buffer_pos < buffer_size && buffer[buffer_pos] == '=') {
            buffer_pos++;
            infoAtomo.atomo = MAIOR_IGUAL;
        } else {
            infoAtomo.atomo = MAIOR;
        }
    }
    else if (buffer[buffer_pos] == '=') {
        buffer_pos++;
        infoAtomo.atomo = IGUAL;
    }
    else {
        printf("# %d:erro lexico\n", nLinha);
        exit(1);
    }

    // Imprimir o átomo reconhecido (exceto EOS)
    

    return infoAtomo;
}


void reconhece_comentario(TInfoAtomo *infoAtomo) {
    int inicio_linha = nLinha;
    buffer_pos += 2; // Pular (*
    
    while (buffer_pos < buffer_size) {
        if (buffer[buffer_pos] == '\n') {
            nLinha++;
        }
        if (buffer[buffer_pos] == '*' && buffer_pos + 1 < buffer_size && buffer[buffer_pos + 1] == ')') {
            buffer_pos += 2; // Pular *)
            infoAtomo->atomo = COMENTARIO;
            infoAtomo->linha = inicio_linha;
            return;
        }
        buffer_pos++;
    }
    
    // Comentário não fechado
    printf("# %d:erro lexico\n", inicio_linha);
    exit(1);
}

void reconhece_constint(TInfoAtomo *infoAtomo) {
    int valor = 0;
    
    // Ler dígitos
    while (buffer_pos < buffer_size && isdigit(buffer[buffer_pos])) {
        valor = valor * 10 + (buffer[buffer_pos] - '0');
        buffer_pos++;
    }
    
    // Verificar notação exponencial
    if (buffer_pos < buffer_size && buffer[buffer_pos] == 'd') {
        buffer_pos++;
        if (buffer_pos < buffer_size && buffer[buffer_pos] == '+') {
            buffer_pos++;
        } else if (buffer_pos < buffer_size && buffer[buffer_pos] == '-') {
            // Rejeitar expoente negativo conforme especificação
            printf("# %d:erro lexico\n", nLinha);
            exit(1);
        }
        
        if (buffer_pos >= buffer_size || !isdigit(buffer[buffer_pos])) {
            printf("# %d:erro lexico\n", nLinha);
            exit(1);
        }
        
        int expoente = 0;
        while (buffer_pos < buffer_size && isdigit(buffer[buffer_pos])) {
            expoente = expoente * 10 + (buffer[buffer_pos] - '0');
            buffer_pos++;
        }
        
        // Calcular valor final (apenas multiplicação por 10^n)
        for (int i = 0; i < expoente; i++) {
            valor *= 10;
        }
    }
    
    // armazena o valor reconhecido e o tipo de átomo
    infoAtomo->atributo.numero = valor;
    infoAtomo->atomo = CONSTINT;
}

void reconhece_constchar(TInfoAtomo *infoAtomo) {
    buffer_pos++; // Pular '
    
    if (buffer_pos >= buffer_size || buffer[buffer_pos] == '\n' || buffer[buffer_pos] == '\'') {
        printf("# %d:erro lexico\n", nLinha);
        exit(1);
    }
    
    char caractere = buffer[buffer_pos];
    buffer_pos++;
    
    if (buffer_pos >= buffer_size || buffer[buffer_pos] != '\'') {
        printf("# %d:erro lexico\n", nLinha);
        exit(1);
    }
    
    buffer_pos++; // Pular '
    
    // armazena o valor reconhecido e o tipo de átomo
    infoAtomo->atributo.ch = caractere;
    infoAtomo->atomo = CONSTCHAR;
}

void reconhece_identifier(TInfoAtomo *infoAtomo) {
    int inicio_pos = buffer_pos;
    int tamanho = 0;
    
    // Primeiro caractere: letra ou _
    if (isalpha(buffer[buffer_pos]) || buffer[buffer_pos] == '_') {
        buffer_pos++;
        tamanho++;
    } else {
        printf("# %d:erro lexico\n", nLinha);
        exit(1);
    }
    
    // Caracteres seguintes: letras, dígitos ou _
    while (buffer_pos < buffer_size && 
           (isalnum(buffer[buffer_pos]) || buffer[buffer_pos] == '_')) {
        buffer_pos++;
        tamanho++;
    }
    
    // Verificar tamanho máximo
    if (tamanho > 15) {
        printf("# %d:erro lexico\n", nLinha);
        exit(1);
    }
    
    // Copiar lexema
    strncpy(infoAtomo->atributo.id, buffer + inicio_pos, tamanho);
    infoAtomo->atributo.id[tamanho] = '\0';
    
    // Verificar palavras reservadas (case-sensitive, apenas minúsculas)
    if (strcmp(infoAtomo->atributo.id, "true") == 0) infoAtomo->atomo = TRUE;
    else if (strcmp(infoAtomo->atributo.id, "false") == 0) infoAtomo->atomo = FALSE;
    else if (strcmp(infoAtomo->atributo.id, "div") == 0) infoAtomo->atomo = DIV;
    else if (strcmp(infoAtomo->atributo.id, "or") == 0) infoAtomo->atomo = OR;
    else if (strcmp(infoAtomo->atributo.id, "and") == 0) infoAtomo->atomo = AND;
    else if (strcmp(infoAtomo->atributo.id, "not") == 0) infoAtomo->atomo = NOT;
    else if (strcmp(infoAtomo->atributo.id, "if") == 0) infoAtomo->atomo = IF;
    else if (strcmp(infoAtomo->atributo.id, "then") == 0) infoAtomo->atomo = THEN;
    else if (strcmp(infoAtomo->atributo.id, "else") == 0) infoAtomo->atomo = ELSE;
    else if (strcmp(infoAtomo->atributo.id, "while") == 0) infoAtomo->atomo = WHILE;
    else if (strcmp(infoAtomo->atributo.id, "do") == 0) infoAtomo->atomo = DO;
    else if (strcmp(infoAtomo->atributo.id, "begin") == 0) infoAtomo->atomo = BEGIN;
    else if (strcmp(infoAtomo->atributo.id, "end") == 0) infoAtomo->atomo = END;
    else if (strcmp(infoAtomo->atributo.id, "read") == 0) infoAtomo->atomo = READ;
    else if (strcmp(infoAtomo->atributo.id, "write") == 0) infoAtomo->atomo = WRITE;
    else if (strcmp(infoAtomo->atributo.id, "var") == 0) infoAtomo->atomo = VAR;
    else if (strcmp(infoAtomo->atributo.id, "program") == 0) infoAtomo->atomo = PROGRAM;
    else if (strcmp(infoAtomo->atributo.id, "char") == 0) infoAtomo->atomo = CHAR;
    else if (strcmp(infoAtomo->atributo.id, "integer") == 0) infoAtomo->atomo = INTEGER;
    else if (strcmp(infoAtomo->atributo.id, "boolean") == 0) infoAtomo->atomo = BOOLEAN;
    else infoAtomo->atomo = IDENTIFICADOR;
}

//##############################
// ASDR
//##############################

void pular_comentarios() {
    while (lookahead == COMENTARIO) {
        infoAtomo = obter_atomo();
        lookahead = infoAtomo.atomo;
    }
}

// recebe um atomo que deveria estar no inicio do buffer, ou seja, lookhead
void consome(TAtomo atomo) {
    pular_comentarios();
    if (lookahead == atomo) {
        infoAtomo = obter_atomo();
        lookahead = infoAtomo.atomo;
        pular_comentarios();
    } else {
        printf("# %d:erro sintatico, esperado [%s] encontrado [%s]\n", 
               infoAtomo.linha, nomeTokenErro[atomo], nomeTokenErro[lookahead]);
        exit(1);
    }
}

int cont_rotulo = 0;

// Gera rótulos para instruções MEPA de desvio
int proximo_rotulo(){
    cont_rotulo++;
    return cont_rotulo;
}

int endereco_aux = 0;

// Hash for identifiers; returns a valid symbol-table bucket.
int hashMack(char *s) {
    unsigned int hash = 0;
    while (*s != '\0') {
        hash = (hash * 31u + (unsigned char)*s++) % PRIME_NUM;
    }
    return (int)hash;
}

// Inicializa a tabela de símbolos responsável pela parte semântica
void inicializa_tabela_simbolos(TTabelaSimbolos *tabela){
    for (int i = 0; i < PRIME_NUM; i++){
        tabela->entradas[i] = NULL;
    }
}

// Busca o endereço correspondente de uma variável na tabela de símbolos, e se não tiver emite uma mensagem de erro semântico
int busca_tabela_simbolos(TTabelaSimbolos *tabela, char *identificador){
    int i = hashMack(identificador);
    TNo *aux = tabela->entradas[i];

    while(aux != NULL){
        if (strcmp(aux->ID, identificador) == 0) return aux->endereco;
        aux = aux->prox;
    }

    printf("# %d:erro semantico, [%s] nao declarado\n",infoAtomo.linha,identificador); // Erro semântico para variáveis não declaradas
    exit(1);
}

// Insere uma variável na tabela de símbolos, e caso seu identificador já exista emite uma mensagem de erro semântico
void insere_tabela_simbolos(TTabelaSimbolos *tabela, char *identificador){
    int i = hashMack(identificador);
    TNo *aux = tabela->entradas[i];

    while(aux != NULL){
        if (strcmp(aux->ID, identificador) == 0){
             printf("# %d:erro semantico, [%s] ja declarado\n",infoAtomo.linha,identificador); // Erro semântico para variáveis já declaradas
             exit(1);
        }
        aux = aux->prox;
    }

    TNo *newnode = malloc(sizeof(TNo));
    strcpy(newnode->ID,identificador);
    newnode->endereco = endereco_aux++;
    newnode->prox = tabela->entradas[i];
    tabela->entradas[i] = newnode;
    tabela->len++;
}

// Imprime as entradas das variáveis na tabela de símbolos e seus respectivos endereços
void print_tabela_simbolos(TTabelaSimbolos *tabela){
    printf("\nTABELA DE SIMBOLOS\n");
    for (int i = 0; i < PRIME_NUM; i++){
        TNo *aux = tabela->entradas[i];
        while (aux != NULL){
            printf("Entrada Tabela Simbolos: [%d] => %s | Endereco: %d\n",i,aux->ID,aux->endereco);
            aux = aux->prox;
        }
    }
}

// ###
// Gramáticas
// ###

// <type> ::= char | integer | boolean
void type(){
    switch (lookahead){
        case INTEGER: consome(INTEGER); break;
        case CHAR: consome(CHAR); break;
        case BOOLEAN: consome(BOOLEAN); break;
        default: 
            printf("# %d:erro sintatico, esperado [integer|char|boolean] encontrado [%s]\n", 
                   infoAtomo.linha, nomeTokenErro[lookahead]);
            exit(1);
    }
}

// <factor> ::= identifier | constint | constchar | ‘(’ <expression> ‘)’ | not <factor> | true | false
void factor(){
    switch (lookahead){
        case IDENTIFICADOR:{
            int endereco = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
            printf("\tCRVL %d\n",endereco); // Carrega valor
            consome(IDENTIFICADOR);
            break;
        }
        case CONSTINT: 
            printf("\tCRCT %d\n",infoAtomo.atributo.numero); // Carrega constante inteira
            consome(CONSTINT);
            break;
        case CONSTCHAR:
            consome(CONSTCHAR);
            break;
        case LEFT_PARENTHESE: 
            consome(LEFT_PARENTHESE); 
            expression(); 
            consome(RIGHT_PARENTHESE); 
            break;
        case NOT: 
            consome(NOT); 
            factor(); 
            break;
        case TRUE:
            printf("\tCRCT 1\n"); // true = 1
            consome(TRUE); 
            break;
        case FALSE:
            printf("\tCRCT 0\n"); // false = 0
            consome(FALSE); 
            break;
        default: 
            printf("# %d:erro sintatico, esperado [identifier|constint|constchar|(|not|true|false] encontrado [%s]\n", 
                   infoAtomo.linha, nomeTokenErro[lookahead]);
            exit(1);
    }
}

// <expression> ::= <simple_expression> [ <relational_operator> <simple expression> ]
void expression(){
    simple_expression();
    pular_comentarios();
    if (lookahead == DIFERENTE || lookahead == MENOR || lookahead == MENOR_IGUAL || 
        lookahead == MAIOR_IGUAL || lookahead == MAIOR || lookahead == IGUAL || 
        lookahead == OR || lookahead == AND){
        int save = lookahead;
        relational_operator();
        simple_expression();
        if (save == DIFERENTE) printf("\tCMDG\n"); //  Comparação de desigualdade
        else if (save == MENOR) printf("\tCMME\n"); // Comparação de inferioridade
        else if (save == MENOR_IGUAL) printf("\tCMEG\n"); // Comparação de inferioridade ou igualdade
        else if (save == MAIOR_IGUAL) printf("\tCMAG\n"); // Comparação de superioridade ou igualdade
        else if (save == MAIOR) printf("\tCMMA\n"); // Comparação de superioridade
        else if (save == IGUAL) printf("\tCMIG\n"); // Comparação de igualdade
        else if (save == OR) printf("\tDISJ\n"); // Disjunção (OR)
        else if (save == AND) printf("\tCONJ\n"); // Conjunção (AND)
    }
}

// <multiplying_operator> ::= ‘*’ | div
void multiplying_operator(){
    switch(lookahead){
        case OP_MULT: consome(OP_MULT); break;
        case DIV: consome(DIV); break;
        default: 
            printf("# %d:erro sintatico, esperado [*|div] encontrado [%s]\n", 
                   infoAtomo.linha, nomeTokenErro[lookahead]);
            exit(1);
    }
}

// <term> ::= <factor> { <multiplying_operator> <factor> }
void term(){
    factor();
    while (lookahead == OP_MULT || lookahead == DIV) {
        int save = lookahead;
        pular_comentarios();
        multiplying_operator();
        factor();
        if (save == OP_MULT) printf("\tMULT\n"); // Operação de multiplicação
        else printf("\tDIVD\n"); // Operação de divisão
    }
}

// <adding operator> ::= ‘+’ | ‘-’
void adding_operator(){
    switch(lookahead){
        case OP_SOMA: consome(OP_SOMA); break;
        case OP_SUBT: consome(OP_SUBT); break;
        default: 
            printf("# %d:erro sintatico, esperado [+|-] encontrado [%s]\n", 
                   infoAtomo.linha, nomeTokenErro[lookahead]);
            exit(1);
    }
}

// <simple_expression> ::= <term> { <adding_operator> <term> }
void simple_expression(){
    term();
    while (lookahead == OP_SOMA || lookahead == OP_SUBT) {
        int save = lookahead;
        pular_comentarios();
        adding_operator();
        term();
        if (save == OP_SOMA) printf("\tSOMA\n"); // Operação de soma
        else printf("\tSUBT\n"); // Operação de subtração
    }
}

// <relational_operator> ::= ‘<>’ | ‘<’ | ‘<=’ | ‘>=’ | ‘>’ | ‘=’ | or | and
void relational_operator(){
    switch (lookahead){
        case DIFERENTE: consome(DIFERENTE); break;
        case MENOR: consome(MENOR); break;
        case MENOR_IGUAL: consome(MENOR_IGUAL); break;
        case MAIOR_IGUAL: consome(MAIOR_IGUAL); break;
        case MAIOR: consome(MAIOR); break;
        case IGUAL: consome(IGUAL); break;
        case OR: consome(OR); break;
        case AND: consome(AND); break;
        default: 
            printf("# %d:erro sintatico, esperado [<>|<|<=|>=|>|=|or|and] encontrado [%s]\n", 
                   infoAtomo.linha, nomeTokenErro[lookahead]);
            exit(1);
    }
}

// <while_statement> ::= while <expression> do <statement>
void while_statement(){
    int L1 = proximo_rotulo();
    int L2 = proximo_rotulo();
    printf("L%d:\tNADA\n",L1); // Rótulo do laço
    consome(WHILE);
    expression();
    consome(DO);
    printf("\tDVSF L%d\n",L2); // Quebra o laço quando for falso
    statement();
    printf("\tDSVS L%d\n",L1); // Continua o laço quando for verdadeiro
    printf("L%d:\tNADA\n",L2); // Rótulo do laço
}

// <if_statement> ::= if <expression> then <statement> [ else <statement> ]
void if_statement(){
    int L1 = proximo_rotulo();
    int L2 = proximo_rotulo();
    consome(IF);
    expression();
    consome(THEN);
    printf("\tDVSF L%d\n",L1); // Desvia para "else" L%d se for falso
    statement();
    pular_comentarios();
    printf("\tDSVS L%d\n",L2); // Desvia para L%d sempre
    printf("L%d:\tNADA\n",L1);
    if (lookahead == ELSE){
        consome(ELSE);
        statement();
    }
    printf("L%d:\tNADA\n",L2); // Rótulo da condicional
}

// <write_statement> ::= write ‘(’ <variable> { ‘,’ <variable> } ‘)’
void write_statement(){
    consome(WRITE);
    consome(LEFT_PARENTHESE);
    pular_comentarios();
    int endereco = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
    consome(IDENTIFICADOR);
    printf("\tCRVL %d\n",endereco); // Carregar valor
    while (lookahead == VIRGULA) {
        pular_comentarios();
        consome(VIRGULA);
        int endereco = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
        consome(IDENTIFICADOR);
        printf("\tCRVL %d\n",endereco); // Carregar valor
    }
    consome(RIGHT_PARENTHESE);
    printf("\tIMPR\n"); // Impressão
}

// <read_statement> ::= read ‘(’ <variable> { ‘,’ <variable> } ‘)’
void read_statement(){
    consome(READ);
    printf("\tLEIT\n"); // Leitura de valores para as variáveis
    consome(LEFT_PARENTHESE);
    pular_comentarios();
    int endereco = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
    consome(IDENTIFICADOR);
    printf("\tARMZ %d\n",endereco); // Armazena instrução anterior na variável
    while (lookahead == VIRGULA) {
        pular_comentarios();
        consome(VIRGULA);
        int endereco2 = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
        printf("\tARMZ %d\n",endereco2);// Armazena instrução anterior na variável
        consome(IDENTIFICADOR);
    }
    consome(RIGHT_PARENTHESE);
}

// <assignment_statement> ::= <variable> ‘:=’ <expression>
void assignment_statement(){
    int endereco = busca_tabela_simbolos(&tabela,infoAtomo.atributo.id); // busca o endereço da variável na tabela de símbolos, e se não foi declarada no programa ainda emite um erro semântico
    consome(IDENTIFICADOR);
    consome(ASSIGNMENT);
    expression();
    printf("\tARMZ %d\n",endereco); // Armazena instrução anterior na variável
}

// <statement_part> ::= begin <statement> { ‘;’ <statement> } end
void statement_part(){
    consome(BEGIN);
    statement();
    while (lookahead == PONTO_VIRGULA) {
        pular_comentarios();
        consome(PONTO_VIRGULA);
        statement();
    }
    consome(END);
}

// <statement> ::= <assignment_statement> | <read_statement> | <write_statement> | <if_statement> | <while_statement> | <statement_part>
void statement(){
    pular_comentarios();
    switch (lookahead){
        case IDENTIFICADOR: assignment_statement(); break;
        case READ: read_statement(); break;
        case WRITE: write_statement(); break;
        case IF: if_statement(); break;
        case WHILE: while_statement(); break;
        case BEGIN: statement_part(); break;
        default: 
            break;
    }
}

// <variable_declaration> ::= identifier { ‘,’ identifier } ‘:’ <type>
void variable_declaration(){
    pular_comentarios();
    insere_tabela_simbolos(&tabela,infoAtomo.atributo.id); // espera um identificador, e se o identificador já existir na tabela emite um erro semântico de variável já declarada
    consome(IDENTIFICADOR);
    while (lookahead == VIRGULA) { // se tiver mais variáveis a serem declaradas, o laço processa cada uma mas se uma delas já foi declarada anteriormente emite um erro de semântico de varíavel já declarada
        pular_comentarios();
        consome(VIRGULA);
        insere_tabela_simbolos(&tabela,infoAtomo.atributo.id);
        consome(IDENTIFICADOR);
    }
    pular_comentarios();
    consome(DOIS_PONTOS);
    type();
}

// <variable_declaration_part> ::= [ var <variable_declaration> ‘;’{ <variable_declaration> ‘;’ } ]
void variable_declaration_part(){
    pular_comentarios();
    if (lookahead == VAR){
        consome(VAR);
        variable_declaration();
        consome(PONTO_VIRGULA);
        while (lookahead == IDENTIFICADOR) {
            pular_comentarios();
            variable_declaration();
            consome(PONTO_VIRGULA);
        }
        printf("\tAMEM %d\n",tabela.len); // Aloca memória para %d variáveis
    }
}

// <block> ::= <variable_declaration_part> <statement_part>
void block(){
    variable_declaration_part();
    statement_part();
}

// <program> ::= program <identifier> ‘;‘ <block> ‘.’
void program(){
    printf("\tINPP\n"); // Inicia o programa
    consome(PROGRAM);
    consome(IDENTIFICADOR);
    consome(PONTO_VIRGULA);
    block();
    printf("\tPARA\n"); // Encerra o programa
    print_tabela_simbolos(&tabela);
}
