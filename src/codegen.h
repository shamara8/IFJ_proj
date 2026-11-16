/**
 * @brief Enum used to declare the operand type
 */
typedef enum {
    OP_VAR,         /**< Variable operand */
    OP_INT,         /**< Integer operand */
    OP_FLOAT,       /**< Float operand */
    OP_STRING,      /**< String operand */
    OP_BOOL,        /**< Boolean operand */
    OP_LABEL,       /**< Label operand */
    OP_NIL,         /**< Nil operand */
    OP_lABEL,       /**< Label operand (JUMP, CALL...) */
    OP_TYPE,        
    OP_NONE,        /**< No operand */
} OperandType;

/**
 * @brief Operand structure that holds data about operand
 */
typedef struct {
    OperandType type;
    union {
        char* name;         /**< Variable name (OP_VAR, OP_INT...) */
        long intValue;      /**< Integer value */
        double floatValue;  /**< Float value */
        char* stringValue;  /**< String value */
        bool boolValue;     /**< Boolean value */
    } value;
} Operand;

/**
 * @brief Enum used to declare the instruction type
 */
typedef enum {
    INST_MOVE, INST_CREATEFRAME, INST_PUSHFRAME, INST_POPFRAME, INST_DEFVAR, INST_CALL, INST_RETURN,
    INST_PUSHS, INST_POPS, INST_CLEARS, 
    INST_ADD, INST_SUB, INST_MUL, INST_DIV, INST_IDIV,
    INST_LT, INST_GT, INST_EQ,
    INST_LTS, INST_GTS, INST_EQS,
    INST_AND, INST_OR, INST_NOT,
    INST_ADDS, INST_ORS, INST_NOTS,
    INST_INT2FLOAT, INST_FLOAT2INT, INST_INT2CHAR, INST_STRI2UNT, INST_FLOAT2STR, INST_INT2STR,
    INST_INT2FLOATS, INST_FLOAT2INTS, INST_INT2CHARS, INST_STRI2UNTS, INST_FLOAT2STRS, INST_INT2STRS,
    INST_READ, INST_WRITE, INST_CONCAT, INST_STRLEN, INST_GETCHAR, INST_SETCHAR,
    INST_NEWARRAY, INST_ARRAYGET, INST_ARRAYSET,
    INST_TYPE, INST_ISINT,
    INST_TYPES, INST_ISINTS,
    INST_LABEL, INST_JUMP, INST_JUMPIFEQ, INST_JUMPIFNEQ, INST_EXIT,
    INST_JUMPIFEQS, INST_JUMPIFNEQS, 
    INST_BREAK, INST_DPRINT,
} InstructionType;

/**
 * @brief Instruction structure that holds data about instruction
 */
typedef struct {
    InstructionType type;   /**< Instruction type */
    Operand dst;            /**< Destination operand */
    Operand src1;           /**< Source 1 operand */
    Operand src2;           /**< Source 2 operand */
} Instruction;


/**
 * @brief Data structure containing a list of instructions with count and capacity
 */
typedef struct {
    Instruction* instructions;  /**< Array of all instructions */
    int count;                  /**< Count of instructions */
    int capacity;               /**< Capacity of the instructions array */
} InstructionList;

/**
 * @brief Initialuze an InstructionList structure
 * 
 * @param list Pointer to the InstructionList structure to initialize
 */
void InstructionListInit(InstructionList* list);   

/**
 * @brief Add an instruction to the InstructionList
 * 
 * @param list Pointer to the InstructionList structure
 * @param inst The instruction to add
 */
void InstructionListAdd(InstructionList* list, Instruction inst);

/**
 * @brief Free the memory allocated for the InstructionList
 * 
 * @param list Pointer to the InstructionList structure to free
 */
void InstructionListFree(InstructionList *list);

