grammar CHC;

database
    : clause* EOF
    ;

clause
    : expr END
    | expr IMPLIED_BY body END
    ;

functions
    : function* EOF
    ;

function
    : functor (BAR functionBody)? (ARROW functionBody)? RESULT functionResult END
    ;

guides
    : guide* EOF
    ;

guide
    : expr (WITH expr)* (BAR functionBody)? END
    ;

functionResult
    : expr
    ;

functionBody
    : condition (',' condition)*
    ;

condition
    : NOT condition
    | IS_VARIABLE expr
    | expr DECOMPOSE expr
    | expr CALL functor
    | expr UNIFY expr
    | '(' condition ')'
    ;

body
    : expr (',' expr)*
    ;

expr
    : functor
    | VARIABLE
    ;

functor
    : ATOM ('(' (expr (',' expr)*)? ')')?
    | list
    ;

list
    : '[' ']'
    | '[' expr (',' expr)* (BAR expr)? ']'
    ;

END         : '.' ;
IMPLIED_BY  : ':-' ;
ARROW       : '=>' ;
BAR         : '|' ;
WITH        : '&' ;
NOT         : '!' ;
IS_VARIABLE : '?' ;
DECOMPOSE   : '=..' ;
RESULT      : '->' ;
CALL        : ':=' ;
UNIFY       : '=' ;

ATOM     : [a-z][a-zA-Z0-9_]*
         | [0-9]+
         | '\'' ( ~['\\] | '\\' . )* '\''
         ;

VARIABLE : [A-Z_][a-zA-Z0-9_]*
         ;

COMMENT       : '%' ~[\r\n]* -> skip ;
BLOCK_COMMENT : '/*' .*? '*/' -> skip ;
WS            : [ \t\r\n]+ -> skip ;
