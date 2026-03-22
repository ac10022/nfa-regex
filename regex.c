/*
 * WHAT IS THIS PROJECT?
 * This is a relatively small project, attempting to develop my own, simple regular expression engine from scratch, using theory of NFAs and Thompson's construction. Theory and research is outlined in comments throughout the library. Current support for metacharacters include alternation (|), kleene stars (*) and parenthesis for captures, all other tokens are treated as normal matching characters; this follows the resource I found here: http://www.csci.viu.ca/~wesselsd/courses/csci439/slides/thompsons.pdf
 * 
 * For optimisation purposes, I have not taken the naive, heavy backtracking algorithm route. Other optimisation practices include:
 *  -> using my custom slab allocator to avoid the overhead of many malloc() calls; the slab allocator instead creates a pool of contiguous memory in which I store my NFA states.
 *  -> to improve efficiency of evaluation, I've used flags to replace graph traversals, to check whether we have nodes already in our evaluation sets. 
 */

#include "regex.h"
#include "list.h"
#include <stdio.h>

/*
 * Helper functions for converting Regex expr string literals -> RPN representations using charlists.
 */

char* R_MakeCharListFromLiteral(const char* literal) {
    char* charlist = NULL;
    list_from_string_literal(charlist, literal);
    return charlist;
}

void R_FreeCharList(char* charlist) {
    list_free(charlist);
    charlist = NULL;
}

enum {
    PRES_OPERAND =  1<<1,
    PRES_1 =        1<<2,
    PRES_2 =        1<<3,
    PRES_3 =        1<<4,
};

unsigned int R_GetPresedence(char c) {
    switch (c) {
        case '*': return PRES_3;
        case '.': return PRES_2;
        case '|': return PRES_1;
        default:  return PRES_OPERAND;
    }
}

bool R_IsQuantifier(char c) {
    return R_GetPresedence(c) >= PRES_2;
}

bool R_IsAlternation(char c) {
    return c == '|';
}

bool R_IsConcatenation(char c) {
    return c == '.';
}

bool R_IsKleeneStar(char c) {
    return c == '*';
}

bool R_IsOpenParenthesis(char c) {
    return c == '(';
}

bool R_IsClosedParenthesis(char c) {
    return c == ')';
}

bool R_IsOperand(char c) {
    return  !R_IsOpenParenthesis(c)
            && !R_IsClosedParenthesis(c)
            && R_GetPresedence(c) == PRES_OPERAND;
}

bool R_ShouldInsertConcatOperator(char cur, char next) {
    bool cur_valid = R_IsOperand(cur) || R_IsClosedParenthesis(cur) || R_IsQuantifier(cur);
    bool next_valid = R_IsOperand(next) || R_IsOpenParenthesis(next);
    return cur_valid && next_valid;
}

/*
 * We want to take an expression (e.g., abc) and convert it into an expression expressible as RPN
 * To do this we denote the operations:
 *  -> (*) Kleene star
 *  -> (|) OR
 *  -> (.) Conctenation
 * With precedence levels:
 *  3: (*)
 *  2: (.)
 *  1: (|)
 * (C1) And pre-Shunting Yard we make the operations explicit:
 *  -> OperandOperand (e.g., ab) -> Operand . Operand (e.g., a.b)
 *  -> Operand( (e.g., a( ) -> Operand.( (e.g., a.( )
 *  -> QuantifierOperand (e.g., *b) -> Quantifier.Operand (e.g., *.b)
 *  -> QuantifierParenthesis (e.g., *( ) -> Quantifier.Parenthesis (e.g., *.( )
 */

/*
 * Formats a charlist ready for Shunting Yard: see (C1)
 */ 
void R_FormatForShuntingYard(char* charlist) {
    for (size_t i = 0; i < list_count(charlist) - 1; i++)
    {
        char cur = list_get(charlist, i);
        char next = list_get(charlist, i + 1);

        if (R_ShouldInsertConcatOperator(cur, next)) {
            list_insert_at(charlist, i + 1, '.');
            i++;
        }
    }
}

/*
 * SHUNTING YARD PROCESS (C2)
 * Shunting Yard makes use of an output queue (the final RPN) and an operator stack to hold tokens on temporarily during the algorithm
 *  -> If we have a character (e.g., 'a') push it straight to the output
 *  -> If we have an operator (e.g., . or |), while the operator on the stack has higher or equal precedence than the current one, pop it from the stack to the output, then push the current operator onto the stack
 *  -> If we encounter '(', push it to the stack.
 *  -> If we encounter ')', pop operators from the stack to the output until we hit a '(', then pop and discard the '('
 */

/*
 * Performs Shunting Yard on a formatted regex token charlist: see (C2)
 */ 
void R_PerformShuntingYard(char* charlist) {
    if (list_count(charlist) == 0) return;

    char* stack = NULL;
    char* output = NULL;

    for (size_t i = 0; i < list_count(charlist); i++)
    {
        char cur = list_get(charlist, i);
        
        // if we have a character (e.g., 'a') push it straight to the output
        if (R_IsOperand(cur)) {
            list_add(output, cur); 
        }
        // if we encounter ')', pop operators from the stack to the output until we hit a '(', then pop and discard the '('
        else if (R_IsClosedParenthesis(cur)) {
            while (list_count(stack) > 0 
                   && !R_IsOpenParenthesis(list_peek(stack))) {
                list_add(output, list_pop(stack));
            }
            list_pop(stack);
        }
        // if we encounter '(', push it to the stack
        else if (R_IsOpenParenthesis(cur)) {
            list_add(stack, cur);
        }
        // if we have an operator (e.g., . or |), while the operator on the stack has higher or equal precedence than the current one, pop it from the stack to the output, then push the current operator onto the stack
        else if (R_IsQuantifier(cur) || R_IsAlternation(cur)) {
            while (list_count(stack) > 0) {
                char top = list_peek(stack);
                if (R_IsOpenParenthesis(top)) break; // we skip all parenthesis
                
                if (R_GetPresedence(top) >= R_GetPresedence(cur)) {
                    list_add(output, list_pop(stack));
                } else {
                    break;
                }
            }
            list_add(stack, cur);
        }
    }

    // flush rest of the stack
    while (list_count(stack) > 0) {
        list_add(output, list_pop(stack));
    }

    // copy output to our charlist
    list_copy(output, charlist);

    list_free(stack);
    list_free(output);
}

char* R_ParseRegexToRPN(const char* literal) {
    char* charlist = R_MakeCharListFromLiteral(literal);
    R_FormatForShuntingYard(charlist);
    R_PerformShuntingYard(charlist);
    return charlist;
}

/*
 * WHAT IS THOMPSON'S CONSTRUCTION?
 * Provides construction rules for all basic Regex operations: concatenations, Kleene star and OR
 * Successive applications allow us to build a NFA to match any Regex
 * 
 * FOR SINGLE LETTER (https://prnt.sc/HehQJkPW6C-N) (C4)
 * Each machine has a single start and accept state, for a single letter, we have a single transition, accepting that letter, from the start to accept state.
 * 
 * FOR CONCATENATION (https://prnt.sc/rFSoC0r54XbO) (C5)
 * If we have machines M1 and M2, then we can represent the concatenation of these machines by running a null transition (denoted epsilon) between the accept state of M1 and the start state of M2. The null transition is a free move, the machine can transition without consuming an input character.
 * 
 * FOR KLEENE STAR (https://prnt.sc/hnU36Sm4D94t) (C6)
 * We add new start and accept states around a given machine M1, and then use null transitions to create a loop around M1, as denoted in the image.
 * 
 * FOR OR OPERATION (https://prnt.sc/o4UJChplWyyJ) (C7)
 * We have a new start state which runs null transitions into two different machines M1 and M2, then running null transitions out of their respective accept states into a new accept state.
 * 
 * Thompson's construction will produce larger state machines than are actually required. This is because it is lazy, but construction ensures all produced machines must also be valid.
 * 
 * Since the machines produced are non-deterministic, the machine takes all valid paths simultaneously and stops on the following condition: 
 * -> if we have the final accept state in our set of current states, and no more non-null inputs, then we return ACCEPT
 */

#include "slab.h"
#include <assert.h>

typedef enum {
    MATCH,
    SPLIT,
    ACCEPT,
} Opcode;

typedef struct State State;

struct State {
    int opcode; // type of transition: from Opcode enum
    char matching_char; // if Opcode == MATCH, the character to match by

    State* out; // normal out transition
    State* second_split_out; // if Opcode == SPLIT, second transition out

    int list_gen; // we keep track of the step of evaluation to prevent having to check states are in our sets
};

typedef struct {
    State* start_state; // beginning of the machine
    State* final_accept_state;
    size_t machine_counter; // we want list_gen to be monotonically increasing, since cleaning each state's list_gen -> 0 each time, we can just use this as a tallying initial list_gen for the state of the program
} Machine;

/*
 * NOTE ON SPLIT: we use split interchangeably for an epsilon split or just an epsilon jump
 */

/*
 * Forms a single token match machine and pushes this to the stack: see (C4)
 */
void R_FormSingleCharacterMachine(char token, Machine** stack, S_Cache* initialised_state_cache) {
    // single character accept machine
    State* s1 = (State*)S_SlabAlloc(initialised_state_cache); // new accept state
    s1->opcode = ACCEPT;
    s1->matching_char = 0;
    s1->out = NULL;
    s1->second_split_out = NULL;
    s1->list_gen = 0;

    State* s0 = (State*)S_SlabAlloc(initialised_state_cache); // new start state
    s0->opcode = MATCH;
    s0->matching_char = token; // transition to the accept state if we match this token
    s0->out = s1;
    s0->second_split_out = NULL;
    s0->list_gen = 0;

    Machine m = (Machine){
        .start_state = s0,
        .final_accept_state = s1,
    }; // form a machine with the new start & accept states

    list_add(*stack, m); // and then add this new machine to the stack
}

/*
 * Given two previous machines, embeds these with a new alternation machine and adds this to the stack: see (C5)
 */
void R_FormAlternationMachine(Machine** stack, S_Cache* initialised_state_cache) {
    assert(list_count(*stack) >= 2); // we need to pop 2 elements
    Machine m0 = list_pop(*stack);
    Machine m1 = list_pop(*stack);
    
    State* s0 = (State*)S_SlabAlloc(initialised_state_cache); // new start state
    s0->opcode = SPLIT; // this new start state splits into both popped machines start states
    s0->matching_char = 0;
    s0->out = m0.start_state;
    s0->second_split_out = m1.start_state;
    s0->list_gen = 0;

    State* s1 = (State*)S_SlabAlloc(initialised_state_cache); // new accept state
    s1->opcode = ACCEPT;
    s1->matching_char = 0;
    s1->out = NULL;
    s1->second_split_out = NULL;
    s1->list_gen = 0;

    m0.final_accept_state->opcode = SPLIT;
    m0.final_accept_state->out = s1;
    m0.final_accept_state->second_split_out = NULL;

    m1.final_accept_state->opcode = SPLIT;
    m1.final_accept_state->out = s1;
    m1.final_accept_state->second_split_out = NULL;

    Machine m = (Machine){
        .start_state = s0,
        .final_accept_state = s1,
    }; // create the new alternation machine

    list_add(*stack, m); // push this to the stack
}

/*
 * Pops two machines, feeds the output of the left machine into the start of the right machine to simulate concatenation of states, then pushes the new machine to the stack. See (C7)
 */
void R_FormConcatenationMachine(Machine** stack) {
    assert(list_count(*stack) >= 2); // we need to pop 2 elements
    Machine right = list_pop(*stack);
    Machine left = list_pop(*stack);

    left.final_accept_state->opcode = SPLIT; // left machine output jumps straight into right machine input with null transition
    left.final_accept_state->out = right.start_state;
    left.final_accept_state->second_split_out = NULL;

    Machine m = (Machine) {
        .start_state = left.start_state,
        .final_accept_state = right.final_accept_state,
    };

    list_add(*stack, m); // add new machine to stack
}

/*
 * Pops a machine from the stack, we then create a looping mechanism around this machine using new start + accept machines so that we accept 0 or more of the popped machines. Pushes this new machine to the stack: see (C6)
 */
void R_FormKleeneStarMachine(Machine** stack, S_Cache* initialised_state_cache) {
    assert(list_count(*stack) >= 1); // we need to pop 1 element
    Machine m0 = list_pop(*stack);

    State* s1 = (State*)S_SlabAlloc(initialised_state_cache); // new accept state
    s1->opcode = ACCEPT;
    s1->matching_char = 0;
    s1->out = NULL;
    s1->second_split_out = NULL;
    s1->list_gen = 0;

    State* s0 = (State*)S_SlabAlloc(initialised_state_cache); // new start state
    s0->opcode = SPLIT;
    s0->matching_char = 0;
    s0->out = m0.start_state;
    s0->second_split_out = s1;
    s0->list_gen = 0;

    m0.final_accept_state->opcode = SPLIT;
    m0.final_accept_state->out = m0.start_state; // the old machine accept now splits, either feeding back into itself, another loop
    m0.final_accept_state->second_split_out = s1; // or it feeds out straight into the accept state

    Machine m = (Machine) {
        .start_state = s0,
        .final_accept_state = s1,
    };

    list_add(*stack, m); // add the new machine to the stack
}

/*
 * The RPN representation of the Regex expression allows us to progress through the string charlist linearly and add to the stack based on tokens. This function forms the final machine for a RPN Regex expression.
 */
void R_FormNFA(char* rpn_charlist, S_Cache* initialised_state_cache, Machine* out) {
    // boundary case of empty regex expression
    if (list_count(rpn_charlist) == 0) {
        out->start_state = NULL;
        out->final_accept_state = NULL;
        out->machine_counter = 0;
        return;
    }
    
    // initialise a stack
    Machine* stack = NULL;

    // for each token in our RPN charlist
    for (size_t i = 0; i < list_count(rpn_charlist); i++)
    {
        char token = list_get(rpn_charlist, i);

        // form the corresponding machine, based on the stack and the token
        if (R_IsOperand(token)) {
            R_FormSingleCharacterMachine(token, &stack, initialised_state_cache);
        }
        else if (R_IsAlternation(token)) {
            R_FormAlternationMachine(&stack, initialised_state_cache);
        }
        else if (R_IsConcatenation(token)) {
            R_FormConcatenationMachine(&stack);
        }
        else if (R_IsKleeneStar(token)) {
            R_FormKleeneStarMachine(&stack, initialised_state_cache);
        }
    }

    assert(list_count(stack) == 1); // by end of procedure, for valid RPN regex we should only have one combined machine left in the stack
    Machine final_machine = list_pop(stack);
    list_free(stack);

    // copy the stack machine to the out machine
    out->final_accept_state = final_machine.final_accept_state;
    out->start_state = final_machine.start_state;
    out->machine_counter = 0;
}

/*
 * NFA EVALUATION (C3)
 * Since our graph is non-deterministic, we keep a set of current states representing branches of the graph
 * 
 * Procedures:
 *  -> Epislon closure: given a state, if it is a SPLIT state, we want to add all of the results of the null transitions to the current set, and remove the input state from the set
 *  -> Advance: look at every state in the current set, if a state is a MATCH state and the character matches, add the state it points to to the next set
 *  -> Swap: the next set replaces the current set
 *  -> Check acceptance: after the string is fully consumed, check whether the ACCEPT state (there will only be one) is present in the current set
 * 
 * Process:
 *  1. initialise a "current" set and "next" set 
 *  2. start with the Machine start node, perform epsilon closure
 *  for every character (c) in the input string:
 *      a. check each state in current set, if opcode == MATCH and matching character == c, add its out state to the next set
 *      b. for every state in the next set, perform epsilon closure
 *      c. copy next set to current set, then clear next set
 *      d. if current is empty, return false
 *  3. perform check acceptance
 */

/*
 * Combines the functionality of Advance + Epsilon Closure:
 *  -> if the state is a SPLIT state, add it's out states to the out set
 *  -> otherwise, add it straight to the out set
 */
void R_AddState(State*** out_set, State* reference_state, int list_gen_next) {
    if (reference_state == NULL) return; // invoked by state with no out state or no second out state

    State** states_to_add = NULL;
    list_add(states_to_add, reference_state);

    while (list_count(states_to_add) > 0) {
        State* current_state = list_pop(states_to_add); 

        if (current_state == NULL) continue;
        if (current_state->list_gen == list_gen_next) continue;
        current_state->list_gen = list_gen_next;

        if (current_state->opcode != SPLIT) { 
            // if its a match or accept state, add it straight to the out set
            list_add(*out_set, current_state);
        } 
        else {
            // if we have a SPLIT state, don't add it, but add its out states
            // epsilon closure
            if (current_state->out) list_add(states_to_add, current_state->out);
            if (current_state->second_split_out) list_add(states_to_add, current_state->second_split_out);
        }
    }

    list_free(states_to_add);
}

/*
 * After the string has been fully consumed, we check whether the ACCEPT state is in the current set.
 */
bool R_CheckAcceptance(State*** current) {
    for (size_t i = 0; i < list_count(*current); i++)
    {
        if (list_get(*current, i)->opcode == ACCEPT) return true;
    }
    return false;
}

/*
 * Evaluate a NFA machine, based on specification outlined at: (C3)
 */
bool R_EvaluateNFA(Machine* nfa_machine, const char* input_string) {
    // initialise a "current" set and "next" set 
    State** current = NULL;
    State** next = NULL;
    
    nfa_machine->machine_counter++;
    
    // start with the Machine start node, perform epsilon closure
    R_AddState(&current, nfa_machine->start_state, nfa_machine->machine_counter);

    // for every character (c) in the input string
    for (size_t i = 0; input_string[i] != '\0'; i++)
    {
        list_clear(next);
        nfa_machine->machine_counter++;

        char cur = input_string[i];

        // check each state in current set, if opcode == MATCH and matching character == c, add its out state to the next set
        for (size_t i = 0; i < list_count(current); i++)
        {
            State* cur_state = list_get(current, i);
            if (cur_state->opcode == MATCH
                && cur_state->matching_char == cur) {
                    // combines epsilon closure + advance
                    // when invoked, this checks every state in the next set, using our list_gen counter, and perform epsilon closure
                    R_AddState(&next, cur_state->out, nfa_machine->machine_counter);
            }
        }

        // copy next set to current set
        State** temp = current;
        current = next;
        next = temp;

        // if current set is empty, return false
        if (list_count(current) == 0) break; // failed, but we also want to free
    }
    
    // finally, check ACCEPT state is in our current set
    bool match = R_CheckAcceptance(&current);
    list_free(current);
    list_free(next);
    return match;
}

/*
 * A user-facing struct which encapsulates both the final machine and state cache.
 */
struct Regex {
    Machine* machine;
    S_Cache* state_cache;
};

/*
 * Allocates all essential memory, prepares the state cache, and generates the NFA, then returns the Regex struct object.
 */
Regex* R_MakeRegex(const char* expr) {
    char* charlist = R_ParseRegexToRPN(expr);

    Regex* r = (Regex*)malloc(sizeof(Regex));
    r->machine = (Machine*)malloc(sizeof(Machine));
    r->state_cache = (S_Cache*)malloc(sizeof(S_Cache));
    S_CacheSimpleInit(r->state_cache, sizeof(State));

    R_FormNFA(charlist, r->state_cache, r->machine);
    R_FreeCharList(charlist);
    
    return r;
}

/*
 * Destroys and frees all components on a Regex struct object.
 */
void R_DestroyRegex(Regex* regex) {
    if (regex) {
        if (regex->machine) free(regex->machine);
        if (regex->state_cache) {
            S_CacheDestroy(regex->state_cache);
            free(regex->state_cache);
        }
        free(regex);
        regex = NULL;
    }
}

/*
 * A function which checks whether a string literal (str) exactly matches the Regex expression (regex).
 */
bool R_IsMatch(Regex* regex, const char* str) {
    return R_EvaluateNFA(regex->machine, str);
}