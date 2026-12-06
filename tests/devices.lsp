; devices.lsp -- tuya-devices.lsp's TuyaDevice class against tests/fakedev:
; its methods return the device's answer (JSON) as they always have, now
; over the calls of the single API.  Run by make check with SEATUYA_LIB and
; SEATUYA_LSP_DIR set.  Copyright (c) 2026 David Walther.  ISC licence: see
; COPYING.

(load (string (env "SEATUYA_LSP_DIR") "/tuya-devices.lsp"))

(set 'failed 0)

(define (check name got want)
  (if (= got want)
    (println "PASS: " name)
    (begin (println "FAIL: " name ": got " got ", want " want) (inc failed))))

(set 'KEY "0123456789abcdef" 'DEV "bfa1b2c3d4e5f60718293a")

(define (has text what) (true? (and (string? text) (find what text))))

; one object, made once: deleting a context would unbind the d: symbols
; the reader has already made below
(new TuyaDevice 'd)

(dolist (v '("3.3" "3.5"))
  (let (L (string "devices-fake-" v ".log"))
    (let (pid (process (string "./fakedev -v " v " -k " KEY " -i " DEV " -l " L
                               " -t 60 -s {\"1\":false,\"2\":-5,\"3\":\"hello\",\"9\":0}"))
          made nil)
      ; the constructor connects: try it until the fake listens (5 s at most)
      ; (a refused connect is a throw, which catch also returns true for)
      (dotimes (i 50 made)
        (catch (d v "127.0.0.1" DEV KEY) 'err)
        (if d:handle (set 'made true) (sleep 100)))
      (check (string v " constructed") made true)
      (check (string v " status") (has (d:status) "\"hello\"") true)
      (check (string v " turn-on") (has (d:turn-on 1) "\"1\":true") true)
      (check (string v " set-value int") (has (d:set-value 2 450) "450") true)
      (check (string v " set-value string") (has (d:set-value 3 "world") "world") true)
      (check (string v " turn-off") (has (d:turn-off 1) "\"1\":false") true)
      (check (string v " heartbeat") (d:heartbeat) true)
      (check (string v " status after") (has (d:status) "\"world\"") true)
      (check (string v " reconnect") (d:reconnect) true)
      (check (string v " status after reconnect") (has (d:status) "450") true)
      (check (string v " set-multiple-values") (has (d:set-multiple-values '((2 460) (3 "multi"))) "multi") true)
      (check (string v " set-timer finds dp 9") (has (d:set-timer 90) "\"9\":90") true)
      (d:destroy)
      (check (string v " destroyed") d:handle nil)
      (d:destroy)
      (destroy pid)
      (wait-pid pid))
    (sleep 200)
    (let (got (filter (fn (l) (find "CONTROL" l)) (parse (read-file L) "\n")))
      (check (string v " what the device received") got
             '("1 CONTROL 1=true" "1 CONTROL 2=450" "1 CONTROL 3=\"world\"" "1 CONTROL 1=false"
               "2 CONTROL 2=460 3=\"multi\"" "2 CONTROL 9=90")))
    (delete-file L)))

(println failed " failed")
(exit (if (= failed 0) 0 1))
