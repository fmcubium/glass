#include "parse/lexer.h"

using std::uint8_t, std::vector;

// Private helper functions
void Lexer::lexWhitespace() {
    if(input.empty() || !Lexer::isTrait(input[0], Lexer::Space))
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 1;
    while(len < input.size() && Lexer::isTrait(input[len], Lexer::Space))
        len++;

    input = input.substr(len);
}

void Lexer::lexComment() {
    if(input.length() < 2 || !(input[0] == '/' && input[1] == '/'))
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 2;
    while(len < input.size() && input[len] != '\n' && input[len] != '\r')
        len++;
    
    input = input.substr(len);
}

void Lexer::lexIdentifier() {
    if(input.empty() || (!Lexer::isTrait(input[0], Lexer::Alpha) && input[0] != '_'))
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 1;
    while(len < input.size() && (Lexer::isTrait(input[len], Lexer::Alpha | Lexer::Digit) || input[len] == '_'))
        len++;
    
    Token t(Token::Identifier, input.substr(0, len));
    tokens.push_back(t);
    input = input.substr(len);
}

void Lexer::lexNumber() { // i have no clue if this works
    if(input.length() < 2 || 
        !((Lexer::isTrait(input[1], Lexer::Digit) && (input[0] == '+' || input[0] == '-')) || 
            Lexer::isTrait(input[0], Lexer::Digit)))
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 1;
    while(len < input.size() && Lexer::isTrait(input[len], Lexer::Digit))
        len++;

    if(len < input.size() - 1 && (input[len] == '.' || input[len] == 'e')) {
        // float logic
        bool dec = (input[len] == '.');
        len++;
        while(len < input.size() && Lexer::isTrait(input[len], Lexer::Digit))
            len++;

        if(dec && len < input.size() - 1 && input[len] == 'e') {
            if(input[len + 1] == '+' || input[len + 1] == '-')
                len += 2;
            else
                len++;
            
            while(len < input.size() && Lexer::isTrait(input[len], Lexer::Digit))
                len++;

        }

        Token t(Token::FloatLiteral, input.substr(0, len));
        tokens.push_back(t);
        input = input.substr(len);

    }
    else {
        Token t(Token::IntLiteral, input.substr(0, len));
        tokens.push_back(t);
        input = input.substr(len);

    }
    
}

void Lexer::lexOperator() {
    if(input.empty() || !(input[0] == '.' || Lexer::isTrait(input[0], Lexer::Operator)))
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 1;
    if(input[0] == '.') {
        Token t(Token::Operator, input.substr(0, len));
        tokens.push_back(t);
        input = input.substr(len);

        return;
    }
    if(len < input.size() && input.substr(0, len + 1) == "++") {
        len++;

        Token t(Token::Operator, input.substr(0, len));
        tokens.push_back(t);
        input = input.substr(len);

        return;
    }
    if(len < input.size() && input[0] == '-' && (input[len] == '-' || input[len] == '>')) {
        len++;

        Token t(Token::Operator, input.substr(0, len));
        tokens.push_back(t);
        input = input.substr(len);

        return;
    }

    if(len < input.size() && input[len] == '=')
        len++;

    
    Token t(Token::Operator, input.substr(0, len));
    tokens.push_back(t);
    input = input.substr(len);
    
}

void Lexer::lexCharacter() {
    if(input.empty() || input[0] != '\'')
        throw std::logic_error("Failure to meet function precondition");
    
    std::size_t len = 1;
    if(len >= input.size())
        throw GlassError::LexerError("Character is started but is not terminated", '\0');
    else if(input[len] == '\'' || input[len] == '\n' || input[len] == '\r' || input[len] == '\t')
        throw GlassError::LexerError("Invalid character", input[len]);
    
    std::string character;
    if(len < input.size() && input[len] != '\\') {
        len++;
        if(len >= input.size() || input[len] != '\'')
            throw GlassError::LexerError("Character is started but is not terminated", input[len - 1]);

        character += input[len - 1];
        len++;
    }
    else if(len < input.size() && input[len] == '\\') {
        len++;
        if(len >= input.size())
            throw GlassError::LexerError("Unterminated escape sequence", input[len - 1]);
        
        switch(input[len]) {
            case 'n':
                character += '\n';
                break;
            case 'r':
                character += '\r';
                break;
            case 't':
                character += '\t';
                break;
            case '\'':
                character += '\'';
                break;
            case '"':
                character += '\"';
                break;
            case '\\':
                character += '\\';
                break;
            default:
                throw GlassError::LexerError("Invalid escape sequence", input[len]);
        }

        if(len >= input.size() || input[len] != '\'')
            throw GlassError::LexerError("Character is started but is not terminated", input[len - 1]);

        len++;
    }

    Token t(Token::CharLiteral, character);
    tokens.push_back(t);
    input = input.substr(len);
}

// probably broken and needs ffixing
void Lexer::lexString() {
    if(input.empty() || input[0] != '"')
        throw std::logic_error("Failure to meet function precondition");

    std::size_t len = 1;
    std::string str;
    while(len < input.size() && input[len] != '"') {
        if(len < input.size() && input[len] != '\\') {
            len++;
            if(len >= input.size() || input[len] != '\'')
                throw GlassError::LexerError("Character is started but is not terminated", input[len - 1]);

            str += input[len - 1];
            len++;
        }
        else if(len < input.size() && input[len] == '\\') {
            len++;
            if(len >= input.size())
                throw GlassError::LexerError("Unterminated escape sequence", input[len - 1]);
            
            switch(input[len]) {
                case 'n':
                    str += '\n';
                    break;
                case 'r':
                    str += '\r';
                    break;
                case 't':
                    str += '\t';
                    break;
                case '\'':
                    str += '\'';
                    break;
                case '"':
                    str += '\"';
                    break;
                case '\\':
                    str += '\\';
                    break;
                default:
                    throw GlassError::LexerError("Invalid escape sequence", input[len]);
            }

            if(len >= input.size() || input[len] != '\'')
                throw GlassError::LexerError("Character is started but is not terminated", input[len - 1]);

            len++;
        }
    }

    Token t(Token::StringLiteral, str);
    tokens.push_back(t);
    input = input.substr(len);
}