#include "ki_cas_boolean_algebra.h"

#include "ki_cas_node_unary.h"

namespace KiCAS2 {

namespace Node {

const Metadata& logicalNot(const Metadata& arg, NodePool& pool) {
    switch(arg.type){
        case TypeLiteralFalse: return TRUE;                         // ¬FALSE  ⇒  TRUE
        case TypeLiteralTrue:  return FALSE;                        // ¬TRUE  ⇒  FALSE
        case TypeLogicalNot:   return UnaryNode::getChild(arg);     // ¬(¬A)  ⇒  A
        // case TypeLogicalAnd:   return logicalOr(map(&Context::NOT,arg));   // ¬(A ∧ B)  ⇒  ¬A ∨ ¬B
        // case TypeLogicalOr:    return logicalAnd(map(&Context::NOT,arg));  // ¬(A ∨ B)  ⇒  ¬A ∧ ¬B
        default: return Unary::memoiseUnary<TypeLogicalNot>(arg, pool);
    }
}

#define FRAME_RETURN(x) do { \
    const Metadata& ans = x; \
    stack.popFrame(); \
    return ans; \
} while (0);

const Metadata& logicalAnd(NodeStack& stack, NodePool& pool) {
    // Annihilator rule: any condition being FALSE makes the OR expression FALSE
    for(const Metadata* node : stack.lastFrame()) if(node == &FALSE) FRAME_RETURN(FALSE);

    // Identity rule: TRUE conditions are not relevant
    stack.removeFromLastFrame(TRUE);

    //     // Flatten: (A ∧ B) ∧ C  ⇒  A ∧ B ∧ C
    //     flattenCommutative(OP_AND, frame_start);

    //     // Idempotence: A ∧ A  ⇒  A
    //     removeDuplicates(frame_start);

    //     // Complementation: A ∧ ¬A  ⇒  False
    //     if(containsLogicalComplements(frameData(), frameNargs())) FRAME_RETURN(FALSE);

    //     // Disjunctive Normal Forms: A ∧ (B ∨ C)  ⇒  (A ∧ B) ∨ (A ∧ C)
    //     if(convertToDisjunctiveNormalForm(frame_start)) FRAME_RETURN( OR(frameStartIndex()) );

    //     // Result based on number of remaining arguments
    //     switch(frameNargs()){
    //     case 0: FRAME_RETURN(TRUE);  // Removed all conditions for being TRUE, then result must be TRUE
    //     case 1: FRAME_RETURN(stack.back());
    //     default: FRAME_RETURN(memoiseUnorderedNary(OP_AND, frameData(), frameNargs()));
    //     }

    FRAME_RETURN(TRUE);
}

// const Metadata& logicalOr(NodeStack& stack, NodePool& pool) {

// }

// PUB NodeIndex Ctx::OR(StackIndex frame_start) alloc_except {
//     bool performed_rewrite;
//     do {
//         performed_rewrite = false;

//         // Annihilator rule: any condition being TRUE makes the OR expression TRUE
//         for(StackIndex i = frameEndIndex(); i-->frame_start;) if(stack[i] == TRUE) FRAME_RETURN(TRUE);

//         // Identity rule: FALSE conditions are not relevant
//         removeNodeFromCurrentFrame(FALSE);

//         // Flatten: (A ∨ B) ∨ C  ⇒  A ∨ B ∨ C
//         flattenCommutative(OP_OR, frame_start);

//         // Idempotence: A ∨ A  ⇒  A
//         removeDuplicates(frame_start);

//         // Complementation: A ∨ ¬A  ⇒  True
//         if(containsLogicalComplements(frameData(), frameNargs())) FRAME_RETURN(TRUE);

//         // Absorb: A ∨ (A ∧ B) ⇒ A
//         absorb(frame_start);

//         // Complementation OR(AND): A ∨ (B ∧ ¬A) ⇒ A ∨ B
//         performed_rewrite |= removeComplements_OR_AND(frame_start);

//         // Complementation OR(AND,AND): (A ∧ B) ∨ (A ∧ ¬B) ⇒ A
//         performed_rewrite |= removeComplements_OR_AND_AND(frame_start);
//     } while( performed_rewrite );

//     // Result based on number of remaining arguments
//     switch(frameNargs()){
//     case 0: FRAME_RETURN(FALSE);  // Removed all conditions with none being TRUE
//     case 1: FRAME_RETURN(stack.back());
//     default: FRAME_RETURN(memoiseUnorderedNary(OP_OR, frameData(), frameNargs()));
//     }
// }

}  // namespace Node

}  // namespace KiCAS2
