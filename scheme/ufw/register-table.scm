;; Copyright (c) 2022-2026 ufw workers, All rights reserved.
;;
;; Terms for redistribution and use can be found in LICENCE.

(define-module (ufw register-table)
  #:use-module (ice-9 match)
  #:use-module (srfi srfi-1)
  #:use-module (ufw utilities)
  #:export (←
            generate-type-macros
            tabular-macros))

(define (make-frontend-name variant short-type user-pointer? field?)
  (define (frontend-name)
    (stringify (match variant
                 ((f b) f)
                 (_ variant))))
  (string-append "REG"
                 (if field? "f" "")
                 (if user-pointer? "x_" "_")
                 (string-upcase short-type)
                 (if variant (string-upcase (frontend-name)) "")))

(define (make-backend-name variant user-pointer? field?)
  (define (backend-name)
    (stringify (match variant
                 ((f b) b)
                 (_ variant))))
  (string-append "MAKE_"
                 (if variant (string-upcase (backend-name)) "")
                 (if variant "_" "")
                 "REGISTER"
                 (if field? "f" "")
                 (if user-pointer? "x" "")))

(define (make-arg-list variant short-type long-type user-pointer? field? args)
  (let* ((args* (stringify args))
         (long-type* (string-append "REG_TYPE_" (string-upcase long-type)))
         (user-arg (if user-pointer? (! U) '()))
         (field-arg (if field? (! S F) '()))
         (frontend-args (append (! I A) args* (! D) field-arg user-arg))
         (backend-args (append (! I A)
                               (list long-type* short-type)
                               (! D) args* field-arg user-arg)))
    (list user-pointer?
          (string-append (make-frontend-name variant short-type user-pointer? field?)
                         "(" (comma-list frontend-args) ")")
          (string-append (make-backend-name variant user-pointer? field?)
                         "(" (comma-list backend-args) ")"))))

(define (make-generator . args)
  (lambda (v s l u f)
    (make-arg-list v s l u f args)))

(define-syntax-rule (← arg ...)
  (make-generator 'arg ...))

(define (make-type t w)
  (string-append (symbol->string t) (number->string w)))

(define (generate-types ts ws)
  (apply append (map (lambda (t)
                       (map (lambda (w)
                              (cons (make-type (car t) w)
                                    (make-type (cdr t) w)))
                            ws))
                     ts)))

(define (generate-type-macros variants type)
  (define prefixes '((#f #f) (#t #f) (#f #t) (#t #t)))
  (match type
    ((('mnemonics . m) ('widths . w))
     (let ((types (generate-types m w)))
       (concatenate
        (map (lambda (type rest)
               (append
                (concatenate
                 (map (lambda (prefix)
                        (map (lambda (variant)
                               (match variant
                                 ((name handler)
                                  (match prefix
                                    ((user? field?)
                                     (handler name (car type) (cdr type)
                                              user? field?))))))
                             variants))
                      prefixes))
                (if (null? rest) '() '(newline))))
             types
             (append (cdr types) '(()))))))))

(define (print-tabular-macro longest modify spec)
  (match spec
    ((user? frontend backend)
     (format #t "#define ~va ~a~%" (modify spec longest) frontend backend))))

(define* (tabular-macros code longest #:key
                         (predicate (λ _ #t))
                         (modify-width (λ (e n) n)))
  (for-each (lambda (spec)
              (if (eq? spec 'newline)
                  (newline)
                  (print-tabular-macro longest modify-width spec)))
            (filter (lambda (s) (or (eq? s 'newline) (predicate s))) code)))
